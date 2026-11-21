/* st05 (ST05.BIN): STAGE_DOWNTOWN, the game's save label "Downtown" (docs/stages.md). */
/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "actoranim.h"
#include "memmap.h"
#include "mojislot.h"
#include "objhdr.h"
#include "ovl/st05obj.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
#include "bearing.h"

#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "scene.h"
#include "stgreq_ids.h"
#include "actorhelpers.h"
#include "objhdr.h"
#include "plwork.h"

extern u16 Game_stage;

void func_80052528(s32 arg0);

void func_80105C18(s32 arg0);

s32 func_8003648C(void *, u8 *);

void func_8001EC0C(void);
void func_8001F070(void);

void func_801168C0(StgRec *);
void func_801267B0(StgRec *, s32);

s16 Stg_near_move_speed(StgRec *, s32);

void Moji_work_stop_all(void);
extern s8 D_800C1B10[];


void func_80031A4C(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_8003187C(u8 *arg0);

void func_80031824(u8 *arg0);

extern u32 D_8012D9C4[], D_8012DB04[], D_8012DB2C[], D_8012DBEC[], D_8012DC1C[], D_8012DC30[];

/* Stores the addresses of six tables (D_8012D9C4, D_8012DB04, D_8012DB2C, D_8012DBEC, D_8012DC1C, D_8012DC30)
   into scratchpad words 0x58..0x6C. */
void func_8010088C(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8012D9C4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8012DB04);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8012DB2C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8012DBEC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8012DC1C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8012DC30);
}

#include "ovl/stgrect.h"
extern u32 D_8012DCFC[], D_8012DFB8[], D_8012E1F4[], D_8012E438[];
extern u32 D_8012E208[], D_8012E2D0[]; /* 40-byte and 8-byte records, passed on by address */
extern s16 D_8012E44C[];
extern s8 D_800C1B61[], D_800C356D[];
extern s8 D_800B5320[], D_800B5321[], D_800B55FE[];
void func_8005DC10(s32);
void func_80106B28(void);
s32 Map_cell_tile(s16 *);

/* Sets up the draw parameters for the entry D_800C1B61 selects: a rectangle in scratchpad 0x40..0x47, its table word at 0x48, 0x8015C000
 * at 0x4C and the table word at 0x50, the stage-specific flags for entries 0 and 1, then the draw and func_80106B28. Matching: the
 * rectangle table is addressed as the constant it is (include/ovl/stgrect.h, as st07's func_801000B0 and st1e's func_8010011C); with a
 * symbol per table field, the FUNCTIONAL form, the five `addu at,a0,at` come out as `at,at,a0` (5 differing lines). Equivalence tests
 * (kept): src/pc/functest/st05_Stg_entry_setup_dbl.c (recording doubles for the nine callees) and st05_Stg_entry_setup.c (the real callees). */
void Stg_entry_setup(void) {
    s32 o;
    s32 x, y, w, h;
    u32 word;
    func_80022FD4(PS1_P(void, D_8012DCFC[D_800C1B61[0]]));
    o = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(o);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(o);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(o);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(o);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    word = STAGE_RECT_WORD(o);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = word;
    switch (D_800C1B61[0]) {
    case 0:
        if (Sce_flag_test(0x208) != 0) {
            D_800B5320[0] = 4;
            D_800B5321[0] = 0;
            D_800B55FE[0] = -1;
        } else if (Sce_flag_test(0x235) != 0) {
            D_800B5321[0] = 1;
            D_800B5320[0] = 0;
            D_800B55FE[0] = -1;
        } else {
            D_800B55FE[0] = 0;
        }
        if (Sce_flag_test(0x214) != 0 && Sce_flag_test(0x24A) == 0) {
            func_8003AC9C(Map_cell_tile(D_8012E44C), 0xF0000);
            func_8003AC9C(Map_cell_tile(D_8012E44C + 4), 0xF0100);
        }
        break;
    case 1:
        if (Sce_flag_test(9) == 0) {
            D_800B55FE[0] = 1;
        }
        break;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_8012E1F4[D_800C1B61[0]];
    func_8002EA50(PS1_P(void, D_8012DFB8[D_800C1B61[0]]), D_800C356D[0]);
    func_800371A0((u8 *)&D_8012E2D0[D_8012E438[D_800C1B61[0]] * 2], (u8 *)&D_8012E208[D_800C1B61[0] * 10]);
    func_8005DC10(0);
    func_80106B28();
}

/* Handler step on the record's f10 counter. At f10 == 0, 0x3C and 0x5A it sets the record at f28 to mode f08 = 5, 9 and 6
   (f09 = 0 each time). */
void func_80100B5C(TitleCtl *h) {
    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f08 = 5;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f09 = 0;
    }
    if (((StgRec *)h)->f10 == 0x3C) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f08 = 9;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f09 = 0;
    }
    if (((StgRec *)h)->f10 == 0x5A) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->f08 = 6;
        PS1_P(StgRec, ((StgRec *)h)->f28)->f09 = 0;
    }
}

extern u32 D_80137DA0;

/* Handler step on f10. At 0: func_80031824 on the record at f28, sets mask 0x20 of f0A, and writes the Player_work
   saved fix/pos to (0x072C, -1, 0x137B) (fix is the pos shifted up 16 bits), saved rot.y = 0xC00, f448 = 0x30.
   At 0xF: f448 = 0x80 and func_80053A08(0, 7). */
void func_80100BDC(TitleCtl *ctl) {
    if (ctl->f10 == 0) {
        func_80031824(PS1_P(u8, ctl->f28));
        ctl->f0A = ctl->f0A | 0x20;
        PS1_P(PL_WORK, D_80137DA0)->savedFix.x = 0x072C0000;
        PS1_P(PL_WORK, D_80137DA0)->savedFix.y = 0xFFFF0000;
        PS1_P(PL_WORK, D_80137DA0)->savedFix.z = 0x137B0000;
        PS1_P(PL_WORK, D_80137DA0)->savedPos.x = 0x72C;
        PS1_P(PL_WORK, D_80137DA0)->savedPos.y = -1;
        PS1_P(PL_WORK, D_80137DA0)->savedPos.z = 0x137B;
        PS1_P(PL_WORK, D_80137DA0)->savedRot.y = 0xC00;
        PS1_P(PL_WORK, D_80137DA0)->f448 = 0x30;
    }
    if (ctl->f10 == 0xF) {
        PS1_P(PL_WORK, D_80137DA0)->f448 = 0x80;
        func_80053A08(0, 7);
    }
}

void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
extern s8 D_8012E45E;
extern s8 D_8012E45F;

/* Handler step on f10. At 0x1E: Player_work saved rot.y = 0x800, toggles mask 0x02 of Player_work f00, Player_work f448 = 0x30, and puts the record at
   obj into mode f08 = 2 (f0D = 9, f0E = 0xF). At 0xAC: two func_8002D320 calls on that record's f88 (ranges 0x10000F and
   0x120011) with func_8002D404 results built from D_8012E45E and D_8012E45F (0x33, 0x37, 5). */
void func_80100C9C(TitleCtl *ctl) {
    /* NEEDED (formlint): reread `ctl->f10` x2 cached in a new local of the field's own type: 4 differing lines,
     * size 244 -> 240 B. */
    if (ctl->f10 == 0x1E) {
        PS1_P(PL_WORK, D_80137DA0)->savedRot.y = 0x800;
        PS1_P(PL_WORK, D_80137DA0)->f00 ^= 2;
        PS1_P(PL_WORK, D_80137DA0)->f448 = 0x30;
        PS1_P(StgRec, ctl->obj)->f08 = 2;
        PS1_P(StgRec, ctl->obj)->f0D = 9;
        PS1_P(StgRec, ctl->obj)->f0E = 0xF;
    }
    if (ctl->f10 == 0xAC) {
        func_8002D320(PS1_P(StgRec, ctl->obj)->f88, 0x10000F, func_8002D404((u32)(s32)D_8012E45E, 0x33, 0x37, 5));
        func_8002D320(PS1_P(StgRec, ctl->obj)->f88, 0x120011, func_8002D404((u32)(s32)D_8012E45F, 0x33, 0x37, 5));
    }
}

s32 func_8001A050(s32 arg0, StgPos *arg1);

/* Handler step on f10. At 0: subtracts 0x40 from the halfword at +0x18 of the record at f24 and sets mask 0x02 of the first
   byte of the D_80137DA0 record. Every call: when that f24 record's fA6 == 1, func_8001A050(0x111, &pos). */
void func_80100D90(TitleCtl *hdr) {
    StgRec *obj;
    StgRec *linked_obj;
    u8 *stage_record;

    obj = (StgRec *)hdr;
    if (obj->f10 == 0) {
        /* NEEDED: obj->f24 is read twice; caching it in a local instead changes 13 lines and the size, 120 -> 104 B. */
        /* NEEDED (formlint): reread `obj->f24` x2 cached in a new local of the field's own type: 13 differing
         * lines, size 120 -> 104 B. */
        linked_obj = PS1_P(StgRec, obj->f24);
        stage_record = PS1_P(u8, D_80137DA0);
        *(u16 *)((u8 *)linked_obj + 0x18) = *(u16 *)((u8 *)linked_obj + 0x18) - 0x40; /* PS1-layout: halfword f18 of the record */
        *stage_record |= 2;
    }
    obj = PS1_P(StgRec, obj->f24);
    if (obj->fA6 == 1) {
        func_8001A050(0x111, &obj->pos);
    }
}

extern s8 D_8012E45C;
extern s8 D_8012E45D;
extern s8 D_8012E466;
extern s8 D_8012E467;
extern s16 D_8012E468[0x3A];

/* A title phase handler driven by the frame counter f10: at 0 it toggles the player's f00 bit 2 and restarts the glyph index f0A; at 3..5 it draws the
 * glyph pair (f10 - 1) of the pair table that starts at D_8012E45C through the sprite object's f88 (slots 0x10000F and 0x120011); at 0xF the pair
 * D_8012E466/D_8012E467; at 0x1E it plays sound 9; at 0x2D..0x88 it steps through the glyph run D_8012E468 (f0A indexes it: -1 restarts the run, 0 jumps
 * back by the count in the low byte of the next entry) drawing one glyph per frame; at 0x89 it draws D_8012E467 once more. f10 is re-read after every call
 * (the original reloads it). */
void func_80100E08(TitleCtl *ctl) {
    s32 glyph;
    s32 idx;

    if (ctl->f10 == 0) {
        PS1_P(PL_WORK, D_80137DA0)->f00 ^= 2;
        ctl->f0A = 0;
    }
    if ((u32)(ctl->f10 - 3) < 3) {
        /* PS1-layout: D_8012E45C is the first byte of a table of six (s8, s8) glyph pairs (D_8012E45D the second byte of pair 0; D_8012E466/D_8012E467 are
         * pair 5), indexed by the pair f10 - 1; the other units declare the pair bytes as scalars, so each byte is read from its own base. The stride is
         * written as a shift: the `* 2` form folds the -1 into the table address (`%lo(D_8012E45C - 2)`), the original keeps the `addiu -1`. */
        func_8002D320(PS1_P(StgRec, ctl->obj)->f88, 0x10000F, func_8002D404((u32)(s32)PS1_P(s8, PS1_A(&D_8012E45C))[(u32)(ctl->f10 - 1) << 1], 0x33, 0x37, 5));
        func_8002D320(PS1_P(StgRec, ctl->obj)->f88, 0x120011, func_8002D404((u32)(s32)PS1_P(s8, PS1_A(&D_8012E45D))[(u32)(ctl->f10 - 1) << 1], 0x33, 0x37, 5));
    }
    if (ctl->f10 == 0xF) {
        func_8002D320(PS1_P(StgRec, ctl->obj)->f88, 0x10000F, func_8002D404((u32)(s32)D_8012E466, 0x33, 0x37, 5));
        func_8002D320(PS1_P(StgRec, ctl->obj)->f88, 0x120011, func_8002D404((u32)(s32)D_8012E467, 0x33, 0x37, 5));
    }
    if (ctl->f10 == 0x1E) {
        func_80053A08(0, 9);
    }
    if ((u32)(ctl->f10 - 0x2D) < 0x5C) {
        idx = ctl->f0A;
        glyph = D_8012E468[idx];
        if (glyph == -1) {
            ctl->f0A = 0;
        } else if (glyph == 0) {
            ctl->f0A = idx - *(u8 *)&D_8012E468[idx + 1]; /* the low byte of the next entry is the count to jump back by (the original reads one byte) */
        }
        func_8002D320(PS1_P(StgRec, ctl->obj)->f88, 0x120011, func_8002D404((u32)(s32)D_8012E468[ctl->f0A], 0x33, 0x37, 5));
        ctl->f0A++;
    }
    if (ctl->f10 == 0x89) {
        func_8002D320(PS1_P(StgRec, ctl->obj)->f88, 0x120011, func_8002D404((u32)(s32)D_8012E467, 0x33, 0x37, 5));
    }
}

/* The title's first frames (f10 counts them): the player is flagged and f448 set, the object at +0x24 is nudged by -0x80 in x and its f56 rotated by 0xB4 per
 * frame until frame 10, when it is reset; the player's savedRot.y is the bearing of the player to that object. The record pointers are re-read from
 * ctl->f24 and D_80137DA0 at every use (the original reloads them; a local would be shared by cc1). */
void func_8010105C(TitleCtl *ctl) {
    /* NEEDED (formlint): reread `ctl->f10` x3 cached in a new local of the field's own type: 13 differing lines,
     * size 324 -> 312 B. */
    if (ctl->f10 == 0) {
        PS1_P(PL_WORK, D_80137DA0)->f00 |= 2;
        PS1_P(PL_WORK, D_80137DA0)->f448 = 0x30;
        ((StgMove *)PS1_P(StgRec, ctl->obj))->pos.x -= 0x80; /* PS1-layout */
        ((StgMove *)PS1_P(StgRec, ctl->obj))->fix.x = (s32)((u32)((StgMove *)PS1_P(StgRec, ctl->obj))->pos.x << 0x10);
        ((StgMove *)PS1_P(StgRec, ctl->obj))->fix.y = (s32)((u32)((StgMove *)PS1_P(StgRec, ctl->obj))->pos.y << 0x10);
        ((StgMove *)PS1_P(StgRec, ctl->obj))->fix.z = (s32)((u32)((StgMove *)PS1_P(StgRec, ctl->obj))->pos.z << 0x10);
    }
    if (ctl->f10 < 0xA) {
        PS1_P(StgRec, ctl->obj)->f56 += 0xB4;
    }
    if (ctl->f10 == 0xA) {
        PS1_P(StgRec, ctl->obj)->f56 = 0x708;
        PS1_P(StgRec, ctl->obj)->f08 = 3;
        PS1_P(StgRec, ctl->obj)->f0D = 0;
        PS1_P(StgRec, ctl->obj)->f0F = 0;
    }
    PS1_P(PL_WORK, D_80137DA0)->savedRot.y = func_80031198((SVECTOR *)&PS1_P(PL_WORK, D_80137DA0)->pos, (SVECTOR *)&((StgMove *)PS1_P(StgRec, ctl->obj))->pos);
}

void func_8003187C(u8 *rec);

/* Handler step; only at f10 == 0: byte +0x448 of the D_80137DA0 record = 0x81, func_80053A08(0, 5), and when mask 0x01 of the
   first byte of the record at f24 is set, func_8003187C on it and sets mask 0x10 of this record's state. */
void func_801011A0(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *obj;
    u8 *linked_record;

    obj = (StgRec *)h;
    if (obj->f10 == 0) {
        *(u8 *)((u8 *)PS1_P(u8, D_80137DA0) + 0x448) = 0x81; /* PS1-layout: byte at +0x448 of the stage record */
        func_80053A08(0, 5);
        linked_record = PS1_P(u8, obj->f24);
        if (*linked_record & 1) {
            func_8003187C(linked_record);
            obj->state = obj->state | 0x10;
        }
    }
}

/* Empty title-controller handler; returns without reading or changing state. */
void func_80101220(TitleCtl *ctl) {}

/* Handler step; only at f10 == 0: func_80053A08(0, 0xE), then the record at f28 gets f08 = 8 and f0F = 0. */
void func_80101228(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *obj = (StgRec *)h;
    if (obj->f10 == 0) {
        func_80053A08(0, 0xE);
        /* NEEDED: obj->f28 is read twice; caching it in a local instead changes 6 lines and the size, 84 -> 76 B. */
        /* NEEDED (formlint): reread `obj->f28` x2 cached in a new local of the field's own type: 6 differing
         * lines, size 84 -> 76 B. */
        PS1_P(StgRec, obj->f28)->f08 = 8;
        PS1_P(StgRec, obj->f28)->f0F = 0;
    }
}

/* Handler step; only at f10 == 0: two func_8002D320 calls on the f88 of the record at f24 (ranges 0x10000F and 0x120011)
   with func_8002D404 results built from D_8012E45C and D_8012E45D (0x33, 0x37, 5), func_80053A08(0, 8), then that record
   gets f0F = 0 and f08 = 4. */
void func_8010127C(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    if (((StgRec *)h)->f10 == 0) {
        func_8002D320(PS1_P(StgRec, ((StgRec *)h)->f24)->f88, 0x10000F, func_8002D404((u32)(s32)D_8012E45C, 0x33, 0x37, 5));
        func_8002D320(PS1_P(StgRec, ((StgRec *)h)->f24)->f88, 0x120011, func_8002D404((u32)(s32)D_8012E45D, 0x33, 0x37, 5));
        func_80053A08(0, 8);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0F = 0;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f08 = 4;
    }
}

extern s32 D_8012E4DC[0x4C];
extern s32 D_8012E60C[0x4D];
extern s32 D_8012E740[0x14];
extern s32 D_8012E790[0x16];
extern u32 D_80138088;
extern u32 D_8013808C;
extern u32 D_800BC7F0;
void func_8001E6C0(s32, s32, s32);

/* Sets a title object up: picks its text table (D_800BC7F0) and handler table (fA4) by scene flag 0x641, records the two objects
 * D_80138088/D_8013808C in f24/f28, clears f0B, f0C..f0F and sets the state to 1 (the original clears the state before it sets it). */
void func_80101330(StgRec *obj) {
    /* unused frame slot shared with the sibling functions func_80100E08, func_801168C0, func_801178EC (in this unit): the same 32 B frame, registers saved at sp+24/28, unused local area sp+16..23 */
    s32 pad[2]; /* unused: the original's frame is 8 bytes larger than the C needs */

    func_8001E6C0(0, 0, 0);
    if (Sce_flag_test(0x641) != 0) {
        D_800BC7F0 = PS1_A(D_8012E4DC);
        ((StgHdlRec *)obj)->fA4 = PS1_A(D_8012E740);
    } else {
        D_800BC7F0 = PS1_A(D_8012E60C);
        ((StgHdlRec *)obj)->fA4 = PS1_A(D_8012E790);
    }
    *(u32 *)((u8 *)obj + 0x24) = D_80138088; /* PS1-layout: a word view of f24 (the member form lets cc1 sink this store below the D_8013808C load) */
    obj->f28 = D_8013808C;
    obj->f0B = 0;
    obj->state = 0;
    STG_SET_BYTE_QUAD(obj->f0C, obj->f0D, obj->f0E, obj->f0F, 0, 0, 0, 0); /* f0C..f0F cleared as one word */
    obj->state = 1;
}

/* Runs the second word of the table at fA4 as a TitleFn on this record, unless f08 == 0xFF. */
void func_801013E0(StgHdlRec *handler) {
    if (handler->f08 != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, handler->fA4)[1])((TitleCtl *)handler);
    }
}

s32 func_80042238(u8 *);
s32 func_8001DE84(void);
void func_80042314(u8 *);
extern u32 D_80098A58;
extern u8 D_800A395C;
void func_8001A008(u16, s32, s32);
void Cd_enqueue_2(s32, s32, s32);
void func_80030150(s32 *, s16 *);
extern s16 D_800B5206[];
extern s16 D_800AD146;
extern u8 D_80098788;
void func_80101330(StgRec *);
void func_8001D854(u8);
void func_80053AA4(s32);
s32 Camera_move_end_scene_restore(void);
void func_80039C54(VECTOR *, s32, s32, s32);

/* Advance title setup through player creation, CD completion and scene gates.
 * The final state places the player, restores the camera and frees owned
 * children. Proposed name: Title_finish_player_handoff. */
/* FAKEMATCH(ps1-split, edited body): the record base for func_80042314 through PL_BASE_FROM_F09 (PS1 the interior f09 pointer, held across the calls, minus 9; PC the record; user 2026-11-20 09:35, this function only); camera_position.pad through PS1_RESIDUE (R2); functest st05_func_80101420 */
void func_80101420(StgRec *rec) {
    u8 *player_mode;
    VECTOR camera_position;

    D_80137DA0 = PS1_A(D_800B51B0);
    switch (rec->f04) {
    case 0:
        func_80101330(rec);
        rec->f04++;
        break;
    case 1:
        if (func_80042238(PS1_P(u8, D_80137DA0)) == 0) {
            return;
        }
        PS1_P(PL_WORK, D_80137DA0)->kind = 3;
        PS1_P(PL_WORK, D_80137DA0)->f09 = 0;
        PS1_P(PL_WORK, D_80137DA0)->f448 = 0x30;
        rec->f04++;
        break;
    case 2:
        if (rec->f08 != 0xFF) {
            if (func_8001DE84() != 0 && (rec->state & 1)) {
                func_80053AA4(0);
                Cd_enqueue_2(0, 1, 0);
                rec->f04++;
                break;
            }
            func_801013E0((StgHdlRec *)rec);
            func_8001EC0C();
            func_8001F070();
            return;
        }
        rec->f04++;
        break;
    case 3:
        if (D_80098A58 & 0x08000000) {
            return;
        }
        func_8001D854(0x10);
        rec->f04++;
        break;
    case 4:
        if (D_80098788 != 0) {
            return;
        }
        func_8001A008(7, 0, 0);
        rec->f04++;
        break;
    case 5:
        D_800A395C = 1;
        PS1_P(PL_WORK, D_80137DA0)->savedFix.x = 0x07380000;
        PS1_P(PL_WORK, D_80137DA0)->savedFix.y = 0xFFFF0000;
        PS1_P(PL_WORK, D_80137DA0)->savedFix.z = 0x12E30000;
        PS1_P(PL_WORK, D_80137DA0)->savedRot.y = 0x64;
        PS1_P(PL_WORK, D_80137DA0)->fix.x = 0x07380000;
        PS1_P(PL_WORK, D_80137DA0)->fix.y = 0xFFFF0000;
        PS1_P(PL_WORK, D_80137DA0)->fix.z = 0x12E30000;
        PS1_P(PL_WORK, D_80137DA0)->rot.y = 0x64;
        func_80030150(((PlSavedMotionArr *)PS1_P(PL_WORK, D_80137DA0))->savedFix.values, ((PlSavedMotionArr *)PS1_P(PL_WORK, D_80137DA0))->savedPos.values);
        func_80030150(((StgMotionArr *)PS1_P(PL_WORK, D_80137DA0))->fix.values, ((StgMotionArr *)PS1_P(PL_WORK, D_80137DA0))->pos.values);
        player_mode = &((PL_WORK *)D_800B51B0)->f09; /* the original holds this interior pointer across the calls below; PL_BASE_FROM_F09 steps back to the base */
        *player_mode += 1;
        PS1_P(PL_WORK, D_80137DA0)->f00 |= 2;
        camera_position.vx = D_800B51C4[0];
        camera_position.vy = D_800B51C6[0] - 0x96;
        camera_position.vz = D_800B51C8[0];
        PS1_RESIDUE(camera_position.pad); /* the fourth word is PS1 stack residue (func_80039C54 copies all 16 bytes) */
        Camera_move_end_scene_restore();
        func_80039C54(&camera_position, 0x258, ((s16)(u16)D_800B5206[0] - 0x824) & 0xFFF, 0);
        rec->f00 = 0;
        if (!(rec->state & 0x10)) {
            func_8003187C(PS1_P(u8, rec->f24));
        }
        if (!(rec->state & 0x20)) {
            func_80031824(PS1_P(u8, rec->f28));
        }
        D_800AD146 = 0x7F;
        func_80042314(PL_BASE_FROM_F09((PL_WORK *)D_800B51B0, player_mode));
        break;
    }
}

/* Empty title-controller handler; returns without reading or changing state. */
void func_801016E8(TitleCtl *ctl) {}

u8 *func_80031418(void);
u8 *func_80031498(void);

/* Allocates one record with func_80031498 and one with func_80031418 and fills each that is not NULL: f00 = 1, f0C..f0F and f03 = 0,
   f20 = 0xFFFF0000, f24 = 0x145F0000, then func_80030150 converts the fix at +0x1C to pos.
   First: f02 = 9, f04 = 5, f1C = 0x072C0000. Second: f02 = 0x2A, f04 = 0, f1C = 0x07EC0000. */
void func_801016F0(void) {
    StgRec *first_rec;
    StgRec *second_rec;

    first_rec = (StgRec *)func_80031498();
    if (first_rec != NULL) {
        first_rec->f00 = 1;
        first_rec->f02 = 9;
        first_rec->f04 = 5;
        first_rec->f1C = 0x072C0000;
        first_rec->f20 = 0xFFFF0000;
        first_rec->f03 = 0;
        first_rec->f0C = 0;
        first_rec->f0D = 0;
        first_rec->f0E = 0;
        first_rec->f0F = 0;
        first_rec->f24 = 0x145F0000;
        func_80030150(((StgMotionArr *)first_rec)->fix.values, ((StgMotionArr *)first_rec)->pos.values);
    }
    second_rec = (StgRec *)func_80031418();
    if (second_rec != NULL) {
        second_rec->f00 = 1;
        second_rec->f02 = 0x2A;
        second_rec->f1C = 0x07EC0000;
        second_rec->f20 = 0xFFFF0000;
        second_rec->f04 = 0;
        second_rec->f03 = 0;
        second_rec->f0C = 0;
        second_rec->f0D = 0;
        second_rec->f0E = 0;
        second_rec->f0F = 0;
        second_rec->f24 = 0x145F0000;
        func_80030150(((StgMotionArr *)second_rec)->fix.values, ((StgMotionArr *)second_rec)->pos.values);
    }
}

void Cd_enqueue_4_id(u32);
s32 Cd_is_busy(void);
s32 func_8001D878(void);
void func_801019DC(StgRec *);
void func_80101A70(StgRec *);
void func_80101BE4(StgHdlRec *);
void func_80101C24(StgRec *);
void func_80102944(void);
extern s8 D_80137DBC;
extern s8 D_80137DF8;
extern s16 D_8012EF00[];
extern s32 D_800BC7D4;

/* Per-frame function of the record, a switch on f04.
   0: waits for func_80042238(D_800B51B0), then func_801019DC and f04 = 1.
   1: when f08 == 0xFF, f04 = 2 and f05 += 1 and nothing else runs; otherwise, if func_8001DE84() is nonzero, f04 = 6 (f05 = 0, halfword at f06 = 0);
      then, in either case, runs func_80101BE4, func_8001EC0C, func_8001F070.
   2: waits until Cd_is_busy() is 0.   3: Cd_enqueue_4_id(0x20000000).
   4: waits for func_8001D878(), then func_8003187C on the record at f28, func_80101A70, f04 = 5 and falls into 5.
   5: like 1 (f08 == 0xFF -> f04 = 6 and nothing else runs; otherwise func_8001DE84() -> f04 = 6, halfword at f06 = 0, and the rest runs either way), plus func_80102944 when the byte D_80137DBC is
      nonzero; D_80137DF8 selects D_800BC7D4: 0 -> 0, 1 -> D_8012EF00[scratchpad halfword at +2, & 3] << 16.
   6: func_80101C24. */
void func_801017C4(StgRec *rec) {
    u32 phase;

    phase = rec->f04;
    switch (phase) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_801019DC(rec);
            rec->f04 += 1;
            return;
        }
        return;
    case 1:
        if (rec->f08 == 0xFF) {
            rec->f04 += 1;
            rec->f05 += 1;
            return;
        }
        if (func_8001DE84() != 0) {
            rec->f04 = 6;
            rec->f05 = 0;
            STG_SET_BYTE_PAIR(rec->f06, rec->f07, 0, 0);
        }
        func_80101BE4((StgHdlRec *)rec);
        func_8001EC0C();
        func_8001F070();
        return;
    case 2:
        if (Cd_is_busy() != 0) {
            return;
        }
        rec->f04 += 1;
        return;
    case 3:
        Cd_enqueue_4_id(0x20000000);
        rec->f04 += 1;
        return;
    case 4:
        if (func_8001D878() != 0) {
            func_8003187C(PS1_P(u8, rec->f28));
            func_80101A70(rec);
            rec->f04 += 1;
        case 5:
            if (rec->f08 == 0xFF) {
                rec->f04 += 1;
                return;
            }
            if (func_8001DE84() != 0) {
                rec->f04 = 6;
                STG_SET_BYTE_PAIR(rec->f06, rec->f07, 0, 0);
            }
            func_80101BE4((StgHdlRec *)rec);
            func_8001EC0C();
            if (*(u8 *)&D_80137DBC != 0) {
                func_80102944();
            }
            switch ((u8)D_80137DF8) {
            case 0:
                D_800BC7D4 = 0;
                break;
            case 1:
                D_800BC7D4 = (u32)D_8012EF00[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 0x10;
                break;
            }
            func_8001F070();
            return;
        }
        break;
    case 6:
        func_80101C24(rec);
        break;
    }
}

extern u8 D_800A395A;
extern u8 D_800A395B;
extern u8 D_8012E7E8[0x8C]; /* seven 0x14-byte text-block records; func_801019DC passes the second, func_80101A70 the 1st, 3rd..7th */
extern s32 D_8012E874[0x1D];
extern s32 D_8012EE28[4];
u8 *func_8001EAE8(u8 *arg0);

/* Init: f0B = D_800A395A and state = D_800A395B (both overwritten by the zeroing below), func_8001E6C0(0, 0, 0),
   sets D_800BC7F0 = D_8012E874, func_8001EAE8(the second D_8012E7E8 record), fA4 = D_8012EE28, then zeroes f0B, state, f0C (word), D_80137DF8 and D_80137DBC. */
void func_801019DC(StgRec *rec) {
    rec->f0B = D_800A395A;
    rec->state = D_800A395B;
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_8012E874);
    func_8001EAE8(D_8012E7E8 + 0x14);
    ((StgHdlRec *)rec)->fA4 = PS1_A(D_8012EE28);
    rec->f0B = 0;
    rec->state = 0;
    STG_SET_BYTE_QUAD(rec->f0C, rec->f0D, rec->f0E, rec->f0F, 0, 0, 0, 0); /* word over f0C..f0F */
    D_80137DF8 = 0;
    D_80137DBC = 0;
}

extern s32 D_8012E8E8[];
extern s32 D_8012EE38[];
extern u8 D_80137DC0[];
extern s8 D_80137DC4;
extern s8 D_80137DC5;
extern s8 D_80137DC6;
extern s8 D_80137DD4;
extern s8 D_80137DD5;
extern s8 D_80137DD6;

/* After the title loader's CD read, initialise its record, six text blocks and two
 * full-screen tiles. Select the text and handler tables, reset the drawing setup
 * and clear the loader flags. */
void func_80101A70(StgRec *loader) {
    TILE *tile = PS1_P(TILE, PS1_A(D_80137DC0));
    STG_SET_HALF_PAIR(loader->pos.x, loader->pos.y, 0, 0); /* the position's first word */
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_8012E8E8);
    func_8001EAE8(D_8012E7E8);
    func_8001EAE8(D_8012E7E8 + 0x28);
    func_8001EAE8(D_8012E7E8 + 0x3C);
    func_8001EAE8(D_8012E7E8 + 0x50);
    func_8001EAE8(D_8012E7E8 + 0x64);
    func_8001EAE8(D_8012E7E8 + 0x78);
    SetTile(&tile[0]);
    SetTile(&tile[1]);
    tile[1].r0 = 8;
    tile[0].r0 = 8;
    tile[1].g0 = 8;
    tile[0].g0 = 8;
    tile[1].b0 = 8;
    tile[0].b0 = 8;
    tile[1].w = 0x140;
    tile[0].w = 0x140;
    tile[1].h = 0xF0;
    tile[0].h = 0xF0;
    tile[1].x0 = 0;
    tile[0].x0 = 0;
    tile[1].y0 = 0;
    tile[0].y0 = 0;
    setSemiTrans(&tile[0], 1);
    setSemiTrans(&tile[1], 1);
    ((StgHdlRec *)loader)->fA4 = PS1_A(D_8012EE38);
    loader->f0B = 0;
    loader->state = 0;
    STG_SET_BYTE_QUAD(loader->f0C, loader->f0D, loader->f0E, loader->f0F, 0, 0, 0, 0); /* counter word */
    loader->f08 = 1;
    D_80137DF8 = 0;
    D_80137DBC = 0;
}

/* Same as func_801013E0: runs the second word of the table at fA4 as a TitleFn, unless f08 == 0xFF. */
void func_80101BE4(StgHdlRec *handler) {
    if (handler->f08 != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, handler->fA4)[1])((TitleCtl *)handler);
    }
}

void func_80017C30(u32);
void func_801028D0(s32);
void func_8002EE90(s32, s32);
void func_80039820(void);
void Hud_row_take(u8 *, s32, s32, s32, s32);
extern s16 D_80098A72;
extern u8 D_8012EDE0[];

/* A state handler of the title (case 6 of func_801017C4's switch; f06 is its step, stepped at the end of steps 0 and 1). Step 0 waits or queues a CD command: with f05 == 0 it starts
 * sound 10 and func_8001D854(0x40) once (f07), then waits for D_80098A72 and D_80098788 to be zero and the CD to be idle; otherwise it queues Cd_enqueue_2(0, 1, 0) at once. It then falls into step 1:
 * func_8002EE90(0x156, 0x80), D_800BC7F0 = D_8012EDE0, and the player's saved position (0x400, -1, 0x1BE0) and saved fix words, saved rotation y 0x800, flags f00 bit 1 and fBD bit 4,
 * f09 stepped. Step 2 spawns an object (func_80031498; position (0x400, -1, 0x2100), fix words from it), hands it to Hud_row_take and the player to func_80042314, sets D_800A395C, copies f0B
 * and f0A to D_800A395A / D_800A395B and calls func_8001A008(6, 0, 0) after clearing f00. What the scene is is not known. The stores to the object's fB0 and f6E are not guarded in the original
 * (a null object would write to low RAM); the pool does not run out here. */
void func_80101C24(StgRec *record) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *obj;

    switch (record->f06) {
    case 0:
        if (record->f05 == 0) {
            if (record->f07 == 0) {
                record->f07 = 1;
                func_80017C30(0xA);
                func_8001D854(0x40);
            }
            if (D_80098A72 != 0) {
                return;
            }
            if (D_80098788 != 0) {
                return;
            }
            if (Cd_is_busy() != 0) {
                return;
            }
            func_801028D0(1);
            func_80017C30(2);
        } else {
            func_801028D0(1);
            Cd_enqueue_2(0, 1, 0);
        }
        record->f06++;
        /* fall through */
    case 1:
        func_8002EE90(0x156, 0x80);
        D_800BC7F0 = PS1_A(D_8012EDE0);
        func_8001EC0C();
        func_8001F070();
        pl->savedPos.x = 0x400;
        pl->savedPos.y = -1;
        pl->savedPos.z = 0x1BE0;
        pl->savedRot.y = 0x800;
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        pl->f00 |= 2;
        pl->savedFix.x = (u32)(s32)pl->savedPos.x << 16;
        pl->savedFix.y = (u32)(s32)pl->savedPos.y << 16;
        pl->savedFix.z = (u32)(s32)pl->savedPos.z << 16;
        pl->f09++;
        pl->fBD |= 0x10;
        record->f06++;
        break;
    case 2:
        obj = (StgRec *)func_80031498();
        if (obj != NULL) {
            obj->f00 = 1;
            STG_SET_BYTE_QUAD(obj->f0C, obj->f0D, obj->f0E, obj->f0F, 0, 0, 0, 0); /* f0C..f0F cleared as one word */
            obj->f0F = 1;
            obj->pos.x = 0x400;
            obj->pos.y = -1;
            obj->pos.z = 0x2100;
            obj->f02 = 0;
            obj->f04 = 0;
            obj->f03 = 0;
            STG_SET_BYTE_QUAD(obj->f08, obj->f09, obj->state, obj->f0B, 0, 0, 0, 0); /* f08..f0B */
            STG_SET_HALF_PAIR(obj->f44, obj->f46, 0, 0); /* f44, f46 */
            STG_SET_HALF_PAIR(obj->f48, obj->f4A, 0, 0); /* f48, f4A */
            obj->f1C = (u32)(s32)obj->pos.x << 16;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
            obj->f24 = (u32)(s32)obj->pos.z << 16;
        }
        obj->fB0 = 0;
        obj->f6E = 0;
        Hud_row_take((u8 *)obj, 0, 0, 0x60, 0x2C203080);
        func_80042314((u8 *)pl);
        D_800A395C = 1;
        func_80039820();
        D_800A395A = record->f0B;
        D_800A395B = record->state;
        record->f00 = 0;
        func_8001A008(6, 0, 0);
        break;
    }
}

void Cd_enqueue_6(s32 arg0);
void Pool_free_below_entry_area(u8 *);
extern s16 D_800B51B8;

/* Handler step; only at f10 == 0: D_800B51B8 = 3, clears mask 0x02 of Player_work f00, Pool_free_below_entry_area(Player_work)
   and Cd_enqueue_6(0x55). */
void func_80101ED0(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *obj = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (obj->f10 == 0) {
        D_800B51B8 = 3;
        pl->f00 &= 0xFD;
        Pool_free_below_entry_area((u8 *)pl);
        Cd_enqueue_6(0x55);
    }
}


/* Handler step on f10 for the three records at f34, f38.x and f38.z. At 0: their halfword at +0x0A (state and f0B) = 0,
   D_80137DBC = 1, bytes D_80137DC4..6 = 0x40, 0x40, 0x10 and D_80137DD4..6 = 0x48, 0x48, 0x12. At 0x64: the f38.x
   record's halfword at +0x0A = 1. At 0x6C: the f34 and f38.z records' halfword = 1. */
void func_80101F1C(TitleCtl *h) {
    StgRec *a3;
    StgRec *a1;
    StgRec *a2;

    a3 = PS1_P(StgRec, ((StgRec *)h)->f34);
    a1 = PS1_P(StgRec, *(u32 *)&((StgRec *)h)->f38.x);
    a2 = PS1_P(StgRec, *(u32 *)&((StgRec *)h)->f38.z);
    if (((StgRec *)h)->f10 == 0) {
        STG_SET_BYTE_PAIR(a3->state, a3->f0B, 0, 0);
        STG_SET_BYTE_PAIR(a1->state, a1->f0B, 0, 0);
        STG_SET_BYTE_PAIR(a2->state, a2->f0B, 0, 0);
        D_80137DBC = 1;
        D_80137DC4 = 0x40;
        D_80137DC5 = 0x40;
        D_80137DC6 = 0x10;
        D_80137DD4 = 0x48;
        D_80137DD5 = 0x48;
        D_80137DD6 = 0x12;
    }
    if (((StgRec *)h)->f10 == 0x64) {
        STG_SET_BYTE_PAIR(a1->state, a1->f0B, 0x1, 0);
    }
    if (((StgRec *)h)->f10 == 0x6C) {
        STG_SET_BYTE_PAIR(a3->state, a3->f0B, 0x1, 0);
        STG_SET_BYTE_PAIR(a2->state, a2->f0B, 0x1, 0);
    }
}

/* A halfword at 0x0A of a StgRec, written by the handlers below (PS1-layout: overlaps StgRec's state byte and f0B, so it is its own type). */
typedef struct {
    u8 pad0[0xA];
    s16 fA;         /* 0x0A */
} StgHalfA;
STATIC_ASSERT(sizeof(StgHalfA) == 0xC, stghalfa_size);


/* Handler step; only at f10 == 0: func_801028D0(3), the record at f2C gets f09 = 0 and halfword at +0x0A = 0,
   D_80137DBC = 0. */
void func_80101FC0(TitleCtl *hdr) {
    StgRec *record = (StgRec *)hdr;
    StgRec *obj = PS1_P(StgRec, record->f2C);
    StgHalfA *half = PS1_P(StgHalfA, record->f2C);

    if (record->f10 == 0) {
        func_801028D0(3);
        obj->f09 = 0;
        half->fA = 0;
        D_80137DBC = 0;
    }
}


/* Handler step; only at f10 == 0: func_801028D0(1), halfword at +0x0A = 2 in the records at f34, f38 and f38.z,
   D_80137DBC = 1, bytes D_80137DC4..6 = 0x40, 0x40, 0x10 and D_80137DD4..6 = 0x48, 0x48, 0x12 (same table writes as
   func_80101F1C). */
void func_80102008(TitleCtl *hdr) {
    u32 s1 = ((StgRec *)hdr)->f34;
    u32 s2 = *(u32 *)&((StgRec *)hdr)->f38; /* PS1-layout */
    u32 s0 = *(u32 *)&((StgRec *)hdr)->f38.z; /* PS1-layout */

    if (((StgRec *)hdr)->f10 == 0) {
        func_801028D0(1);
        *(u16 *)&PS1_P(StgRec, s1)->state = 2; /* PS1-layout */
        *(u16 *)&PS1_P(StgRec, s2)->state = 2; /* PS1-layout */
        *(u16 *)&PS1_P(StgRec, s0)->state = 2; /* PS1-layout */
        D_80137DBC = 1;
        D_80137DC4 = 0x40;
        D_80137DC5 = 0x40;
        D_80137DC6 = 0x10;
        D_80137DD4 = 0x48;
        D_80137DD5 = 0x48;
        D_80137DD6 = 0x12;
    }
}


/* Handler step; only at f10 == 0: func_801028D0(3), f08 = 2 in the records at f34, f38 and f3C, halfword at +0x0A = 1 in
   the record at f2C, D_80137DBC = 0. */
void func_801020B4(TitleCtl *hdr) {
    StgRec *ctl = (StgRec *)hdr;
    StgRec *record_34;
    StgRec *record_38;
    StgRec *record_3C;
    StgRec *record_2C;

    record_34 = PS1_P(StgRec, ctl->f34);
    /* PS1-layout: record views use the explicit byte offsets below. */
    record_38 = PS1_P(StgRec, *(u32 *)((u8 *)ctl + 0x38));
    /* PS1-layout: record views use the explicit byte offsets below. */
    record_3C = PS1_P(StgRec, *(u32 *)((u8 *)ctl + 0x3C));
    record_2C = PS1_P(StgRec, ctl->f2C);
    if (ctl->f10 == 0) {
        func_801028D0(3);
        record_34->f08 = 2;
        record_38->f08 = 2;
        record_3C->f08 = 2;
        STG_SET_BYTE_PAIR(record_2C->state, record_2C->f0B, 0x1, 0);
        D_80137DBC = 0;
    }
}

/* Handler step; only at f10 == 0: the record at f2C gets f09 = 0 and halfword at +0x0A = 2. */
void func_80102130(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *record = (StgRec *)h;
    StgRec *obj = PS1_P(StgRec, record->f2C);
    StgHalfA *half = PS1_P(StgHalfA, record->f2C);

    if (record->f10 == 0) {
        obj->f09 = 0;
        half->fA = 2;
    }
}

/* Handler step; only at f10 == 0: halfword at +0x0A of the record at f2C = 3. */
void func_80102150(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *obj = (StgRec *)h;
    StgHalfA *half = PS1_P(StgHalfA, obj->f2C);

    if (obj->f10 == 0) {
        half->fA = 3;
    }
}

/* Handler step; only at f10 == 0: halfword at +0x0A of the record at f2C = 4. */
void func_8010216C(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *obj = (StgRec *)h;
    StgHalfA *half = PS1_P(StgHalfA, obj->f2C);

    if (obj->f10 == 0) {
        half->fA = 4;
    }
}

/* Handler step; only at f10 == 0: clears mask 0x02 of the first byte of the record at f2C, the record at f24 gets f09 = 1
   and halfword at +0x0A = 0, then func_801028D0(1). */
void func_80102188(TitleCtl *hdr) {
    StgRec *record = (StgRec *)hdr;
    StgRec *obj = PS1_P(StgRec, record->f24);
    StgHalfA *half = PS1_P(StgHalfA, record->f24);
    u8 *fl = PS1_P(u8, record->f2C);

    if (record->f10 == 0) {
        fl[0] &= 0xFD;
        obj->f09 = 1;
        half->fA = 0;
        func_801028D0(1);
    }
}

/* A handler of the title controller's table D_8012EE38 (TitleFn): while the counter f10 is 0x19 it sets the sprite object's mode +9 to 4. */
void func_801021D4(TitleCtl *ctl) {
    StgRec *obj = PS1_P(StgRec, ctl->obj);

    if (ctl->f10 == 0x19) {
        obj->f09 = 4;
    }
}

extern u16 D_800B55E8;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 D_800B55F0;
extern u16 D_800B55F2;
extern s16 D_800B55F4;
extern u8 D_800B55F8;
extern s8 D_800B5318;
extern s8 D_800B5319;

/* Handler step on f10. At 0: the record at f24 gets f09 = 0; D_800B55E8/EA/EC halfwords = (0x400, -1, 0x1F00) with the
   matching words D_800B55D8/DC/E0 = (0x04000000, -0x10000, 0x1F000000); D_800B55F2 = 0xC00, D_800B55F8 = 0x80,
   D_800B55F0 and D_800B55F4 = 0; D_80137DBC = 1; the bytes D_80137DC4..6 and D_80137DD4..6 = 8; sets mask 0x02 of Player_work
   f00. For f10 below 0x1A (other than 0), those six bytes grow by 3 per call. Every call: D_800B5318 and D_800B5319 = 0
   while f10 < 0x41, else 0xC. */
void func_801021F4(TitleCtl *h) {
    StgHdlRec *ctl = (StgHdlRec *)h;
    s32 timer;
    PL_WORK *player;
    StgRec *linked_obj;
    s32 channel2_value;
    /* NEEDED: s8 (a plain s32 here changes 12 lines of the object). */
    /* NEEDED (formlint): local `channel0_value`: s8 -> s32: 8 differing lines. */
    s8 channel0_value;
    /* NEEDED: s8 (a plain s32 here changes 6 lines of the object). */
    /* NEEDED (formlint): local `channel1_value`: s8 -> s32: 41 differing lines, size 384 -> 380 B. */
    s8 channel1_value;

    player = (PL_WORK *)D_800B51B0;
    linked_obj = PS1_P(StgRec, ((StgRec *)ctl)->f24);
    timer = ((StgRec *)ctl)->f10;
    if (timer == 0) {
        linked_obj->f09 = 0;
        D_800B55E8 = 0x400;
        D_800B55EA = -1;
        D_800B55EC = 0x1F00;
        D_800B55D8 = 0x04000000;
        D_800B55DC = -0x10000;
        D_800B55E0 = 0x1F000000;
        D_800B55F2 = 0xC00;
        D_800B55F8 = 0x80;
        D_800B55F0 = 0;
        D_800B55F4 = 0;
        D_80137DBC = 1;
        D_80137DD4 = 8;
        D_80137DC4 = 8;
        D_80137DD5 = 8;
        D_80137DC5 = 8;
        D_80137DD6 = 8;
        D_80137DC6 = 8;
        player->f00 |= 2;
    } else if (timer < 0x1A) {
        channel0_value = (u8) D_80137DD4 + 3;
        channel1_value = (u8) D_80137DD5 + 3;
        /* NEEDED (formlint): cast `(u8)` removed (expression): 1 differing line. */
        channel2_value = (u8) D_80137DD6 + 3;
        D_80137DD4 = channel0_value;
        D_80137DC4 = channel0_value;
        D_80137DD5 = channel1_value;
        D_80137DC5 = channel1_value;
        D_80137DD6 = channel2_value;
        D_80137DC6 = channel2_value;
    }
    if (((StgRec *)ctl)->f10 < 0x41) {
        D_800B5318 = 0;
        D_800B5319 = 0;
        return;
    }
    D_800B5318 = 0xC;
    D_800B5319 = 0xC;
}

extern s8 D_800B5318;
extern s8 D_800B5319;

/* Handler step on f10. At 0: D_80137DBC = 0 and the record at f24 gets f09 = 5. On every later call D_800B5318 and
   D_800B5319 = 0. */
void func_80102374(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *record = (StgRec *)h;
    StgRec *obj = PS1_P(StgRec, record->f24);

    if (record->f10 == 0) {
        D_80137DBC = 0;
        obj->f09 = 5;
    } else {
        D_800B5318 = 0;
        D_800B5319 = 0;
    }
}

extern s8 D_800B5224[];
extern s16 D_80137DA8;

/* Handler step on f10. At 0: the record at f24 gets f09 = 6 and state = 0, D_800B55F2 = 0x800, f07 = 0. While f07 == 0 it
   waits for that record's pos.y == -1, then f07 = 1, D_80137DA8 = -0x160, D_800B55F8 = 0x22, D_800B5224[0] = 1,
   D_80137DF8 = 1, f06 = 4. After that, each call counts f06 down to 0 (then D_80137DF8 = 0), adds D_80137DA8 << 12 to
   the Player_work saved fix.y (saved pos.y = fix.y >> 16), D_80137DA8 += 0x30 and saved pos.z -= 0x14. */
void func_801023AC(TitleCtl *hdr) {
    s32 fixed_y;
    s32 countdown;
    StgRec *linked_obj;
    PL_WORK *pl;

    pl = (PL_WORK *)D_800B51B0;
    linked_obj = PS1_P(StgRec, ((StgRec *)hdr)->f24);
    if (((StgRec *)hdr)->f10 == 0) {
        linked_obj->f09 = 6;
        linked_obj->state = 0;
        D_800B55F2 = 0x800;
        ((StgRec *)hdr)->f07 = 0;
    }
    if (((StgRec *)hdr)->f07 == 0) {
        if (linked_obj->pos.y == -1) {
            ((StgRec *)hdr)->f07 = 1;
            D_80137DA8 = -0x160;
            D_800B55F8 = 0x22;
            D_800B5224[0] = 1;
            D_80137DF8 = 1;
            ((StgRec *)hdr)->f06 = 4;
        }
    } else {
        countdown = ((StgRec *)hdr)->f06;
        if (countdown != 0) {
            ((StgRec *)hdr)->f06 = countdown - 1;
        } else {
            D_80137DF8 = 0;
        }
        fixed_y = pl->savedFix.y + (s32)((u32)D_80137DA8 << 0xC);
        pl->savedFix.y = fixed_y;
        pl->savedPos.y = fixed_y >> 0x10;
        D_80137DA8 += 0x30;
        pl->savedPos.z -= 0x14;
    }
}

extern s32 D_800B55E0;
extern s16 D_800B55EC;
extern u8 D_800B55F8;

/* Handler step on f10. At 0: D_800B55F8 = 0, clears mask 0x02 of Player_work f00, D_800B55E0 = D_800B55EC << 16 and the halfword
   at +0x06 = 0. At 0x46: the record at f24 gets f09 = 7. */
void func_8010249C(TitleCtl *hdr) {
    PL_WORK *player;
    StgRec *linked_obj;

    player = (PL_WORK *)D_800B51B0;
    linked_obj = PS1_P(StgRec, ((StgRec *)hdr)->f24);
    if (((StgRec *)hdr)->f10 == 0) {
        D_800B55F8 = 0;
        player->f00 &= 0xFD;
        D_800B55E0 = (s32) ((u32) D_800B55EC << 0x10);
        STG_SET_BYTE_PAIR(((StgRec *)hdr)->f06, ((StgRec *)hdr)->f07, 0, 0);
    }
    if (((StgRec *)hdr)->f10 == 0x46) {
        linked_obj->f09 = 7;
    }
}

/* A handler of the title controller's table D_8012EE38 (TitleFn): at counter 0 it puts the fifth object (f2C) at the position
 * (0x400, -0x400, 0x2108) and the same values as 16.16 words, clears its words +8, +0x44 and +0x48 and halfword +0xC, sets mode +9 and
 * byte +F to 1, and sets byte +F of the second object (obj2) to 1 and bit 1 of the player's flags. */
void func_801024FC(TitleCtl *ctl) {
    StgRec *obj = PS1_P(StgRec, ctl->f2C);
    StgRec *obj2 = PS1_P(StgRec, ctl->obj2);
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (ctl->f10 == 0) {
        obj->pos.x = 0x400;
        obj->pos.y = -0x400;
        STG_SET_BYTE_QUAD(obj->f08, obj->f09, obj->state, obj->f0B, 0, 0, 0, 0);
        STG_SET_BYTE_PAIR(obj->f0C, obj->f0D, 0, 0);
        obj->f09 = 1;
        obj->f0F = 1;
        obj->pos.z = 0x2108;
        STG_SET_HALF_PAIR(obj->f44, obj->f46, 0, 0);
        STG_SET_HALF_PAIR(obj->f48, obj->f4A, 0, 0);
        obj->f1C = (u32)(s32)obj->pos.x << 16;
        obj->f20 = (u32)(s32)obj->pos.y << 16;
        obj->f24 = (u32)(s32)obj->pos.z << 16;
        obj2->f0F = 1;
        pl->f00 |= 2;
    }
}

extern u16 D_80137DAC;
extern u8 D_80137DB0;
extern u16 D_80137DB4;
extern u16 D_80137DB8;

/* Handler step: sets Player_work f168 and f169 from D_80137DB4 and D_80137DB8 (the first is 6 for f09 == 2 and 4, 4 for 7).
   f10 == 0: the record at f2C gets f0D = 1 and f0E += 1; f10 == 1: D_80137DAC, DB0, DB4, DB8 = 0.
   f09 == 2: at f10 == 0 Player_work f448 = 0x81; every call D_80137DB4 = 6; D_80137DB0 = 1 at f10 0xF and 0x2D, cleared (with DAC and
   DB8) at 0x19, and at 0x7D cleared with D_80137DB8 = 6. While DB0 is set, D_80137DB8 follows (D_80137DAC / 3) & 7 as
   6 (2, 5), 0xA (0, 4, 6) or 0 (1, 3, 7), and D_80137DAC += 1.
   f09 == 4: D_80137DB4 = D_80137DB8 = 6.
   f09 == 7: at f10 == 0 Player_work f448 = 0x82; every call D_80137DB4 = 4; DB0 = 1 at f10 0xA, cleared (with DAC and DB8) at 0x3C. While DB0 is set,
   D_80137DB8 follows the same index as 0x16 (0, 4, 6), 0xA (2, 5) or 0 (1, 3, 7). */
void func_80102588(TitleCtl *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *obj = PS1_P(StgRec, ((StgRec *)h)->f2C);

    if (((StgRec *)h)->f10 == 0) {
        obj->f0D = 1;
        obj->f0E = obj->f0E + 1;
    } else if (((StgRec *)h)->f10 == 1) {
        D_80137DAC = 0;
        D_80137DB0 = 0;
        D_80137DB4 = 0;
        D_80137DB8 = 0;
    }
    if (((StgRec *)h)->f09 == 2) {
        if (((StgRec *)h)->f10 == 0) {
            pl->f448 = 0x81;
        }
        D_80137DB4 = 6;
        if (((StgRec *)h)->f10 == 0xF || ((StgRec *)h)->f10 == 0x2D) {
            D_80137DB0 = 1;
        } else if (((StgRec *)h)->f10 == 0x19) {
            D_80137DB0 = 0;
            D_80137DAC = 0;
            D_80137DB8 = 0;
        } else if (((StgRec *)h)->f10 == 0x7D) {
            D_80137DB0 = 0;
            D_80137DAC = 0;
            D_80137DB8 = 6;
        }
        if (D_80137DB0 != 0) {
            switch (((s16)D_80137DAC / 3) & 7) {
            case 2:
            case 5:
                D_80137DB8 = 6;
                break;
            case 0:
            case 4:
            case 6:
                D_80137DB8 = 0xA;
                break;
            case 1:
            case 3:
            case 7:
                D_80137DB8 = 0;
                break;
            }
            D_80137DAC += 1;
        }
    } else if (((StgRec *)h)->f09 == 4) {
        D_80137DB4 = 6;
        D_80137DB8 = 6;
    } else if (((StgRec *)h)->f09 == 7) {
        if (((StgRec *)h)->f10 == 0) {
            pl->f448 = 0x82;
        }
        D_80137DB4 = 4;
        if (((StgRec *)h)->f10 == 0xA) {
            D_80137DB0 = 1;
        }
        if (((StgRec *)h)->f10 == 0x3C) {
            D_80137DB0 = 0;
            D_80137DAC = 0;
            D_80137DB8 = 0;
        }
        if (D_80137DB0 != 0) {
            switch (((s16)D_80137DAC / 3) & 7) {
            case 0:
            case 4:
            case 6:
                D_80137DB8 = 0x16;
                break;
            case 2:
            case 5:
                D_80137DB8 = 0xA;
                break;
            case 1:
            case 3:
            case 7:
                D_80137DB8 = 0;
                break;
            }
            D_80137DAC += 1;
        }
    }
    ((PL_WORK *)D_800B51B0)->f168 = D_80137DB4;
    ((PL_WORK *)D_800B51B0)->f169 = D_80137DB8;
}

/* Handler step on f10. At 0: the record at f2C gets f0D = 1 and f0E += 1. At 0x122: func_8003187C on that record and the
   record at f30 gets f0F = 1. */
void func_80102854(TitleCtl *hdr) {
    StgHdlRec *h = (StgHdlRec *)hdr;
    StgRec *ctl = (StgRec *)h;
    StgRec *record_2C;
    StgRec *record_30;

    record_2C = PS1_P(StgRec, ctl->f2C);
    record_30 = PS1_P(StgRec, ctl->f30);
    /* NEEDED: ctl->f10 is read twice; caching it in a local instead changes 6 lines of the object. */
    /* NEEDED (formlint): reread `ctl->f10` x2 cached in a new local of the field's own type: 6 differing lines. */
    if (ctl->f10 == 0) {
        record_2C->f0D = 1;
        record_2C->f0E = record_2C->f0E + 1;
    }
    if (ctl->f10 == 0x122) {
        func_8003187C((u8 *)record_2C);
        record_30->f0F = 1;
    }
}

extern s8 D_800B5318;
extern s8 D_800B5319;

/* Handler step: D_800B5318 and D_800B5319 = 0. */
void func_801028B8(TitleCtl *h) {
    D_800B5318 = 0;
    D_800B5319 = 0;
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;
/* Fills the D_800C3560..D_800C3571 block: D_800C356C = -1, D_800C356E = 5, D_800C3560 = 0x400, D_800C3562 = -1,
   D_800C3564 = 0x1BE0, D_800C356A = 0x800, D_800C356F = mode, D_800C356D[0] = 0, D_800C3570 and D_800C3571 = 0xFF. */
void func_801028D0(s32 mode) {
    D_800C356C = -1;
    D_800C356E = 5;
    D_800C3560 = 0x400;
    D_800C3562 = -1;
    D_800C3564 = 0x1BE0;
    D_800C356A = 0x800;
    D_800C356F = mode;
    D_800C356D[0] = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

void func_800176DC(void *src, void *dst, s32 blocks);
extern u32 D_80098934[];
extern u8 D_80137DE0[];

/* Takes two primitives (0x28 bytes apart) from the scratchpad allocator at 0x70 (advanced by 0x50), fills the first from
   D_80137DC0 (4 entries of 0x10 bytes per buffer index) and the second from D_80137DE0 (3 entries of 0xC) with
   func_800176DC, makes the second a draw mode with tpage GetTPage(2, 2, 0, 0), and links both into the D_80098934[0]
   ordering table at +0x74. */
void func_80102944(void) {
    u8 *s0;
    u8 *s1;
    P_TAG *ot;

    s0 = PS1_P(u8, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(s0 + 0x50);
    func_800176DC(D_80137DC0 + *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0)) * 0x10, s0, 4);
    s1 = s0 + 0x28;
    func_800176DC(D_80137DE0 + *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0)) * 0xC, s1, 3);
    SetDrawMode(s1, 0, 0, GetTPage(2, 2, 0, 0) & 0xFFFF, 0);
    ot = (P_TAG *)(PS1_P(u8, D_80098934[0]) + 0x74); /* PS1-layout */
    addPrim(ot, s0);
    addPrim(ot, s1);
}

extern u32 D_8012EF08[];

/* Runs the handler of a stage record: calls the function that the table D_8012EF08 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_80102A6C(StgRec *obj) {
    PS1_FN(StgFn, D_8012EF08[obj->f04])(obj);
}

extern u8 D_8012EF50[];
extern u8 D_8012F144[];

/* Per-frame function of the record, switch on f05. 0: func_8002EE90(8, 0x80), f05 = 1 and falls into 1.
   1: once func_80042238(Player_work) is nonzero: func_8001E6C0(0, 0, 0), D_800BC7F0 = D_8012EF50, fA4 = D_8012F144, f0C
   word = 0, Player_work kind = 3, f09 = 1, saved pos = (0x400, -1, 0x1900) with saved fix = pos << 16, saved rot.y =
   0x800 (x, z = 0), f448 = 0, mask 0x10 of fBD set; then f05 = 0, f07 = 0, f04 += 1, func_8001EC0C, func_8001F070. */
void func_80102AA8(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f05) {
    case 0:
        func_8002EE90(8, 0x80);
        obj->f05 += 1;
        /* fallthrough */
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            func_8001E6C0(0, 0, 0);
            D_800BC7F0 = PS1_A(D_8012EF50);
            *(u32 *)((u8 *)obj + 0xA4) = PS1_A(D_8012F144); /* PS1-layout: fA4..fA7 as one word */
            STG_SET_BYTE_QUAD(obj->f0C, obj->f0D, obj->f0E, obj->f0F, 0, 0, 0, 0); /* f0C..f0F cleared as one word */
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedPos.x = 0x400;
            pl->savedPos.y = -1;
            pl->savedPos.z = 0x1900;
            pl->savedRot.y = 0x800;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0;
            pl->fBD |= 0x10;
            pl->savedFix.x = (s32)((u32)pl->savedPos.x << 0x10);
            pl->savedFix.y = (s32)((u32)pl->savedPos.y << 0x10);
            pl->savedFix.z = (s32)((u32)pl->savedPos.z << 0x10);
            obj->f05 = 0;
            obj->f07 = 0;
            obj->f04 += 1;
            func_8001EC0C();
            func_8001F070();
        }
        return;
    }
}

extern u8 D_8012F154[];
extern u8 D_8012F3B8[];

void func_8010301C(StgRec *arg0);
void func_801032A0(StgRec *record);
void func_8001F1DC(void);
void func_8005D7C0(void);

/* Phase handler of the intro scene (record phase f04, sub-phase f05): 0 steps the player record's phase, 1 resets the scene state and sets mask 0x20 of the player's fBD,
 * 2 runs the script step (func_8010301C) and the move step (func_801032A0) every call and goes on once the scene's f06 is 1, 3 waits for func_8001D878() to be nonzero, then stands the player and the part
 * at their start positions (the player at (-0x200, -1, 0x1900) facing 0x940, the part at (-0x1C0, -1, 0x1978)), 4 calls the function at
 * +4 of the block at +0xA4 with the scene, only when f08 is not 0xFF, and goes on once its f06 is 1 (when f08 is 0xFF it skips the call and goes on at once). A nonzero func_8001DE84() sets f06 = 1 at entry, which the step functions read. */
void func_80102BDC(StgRec *scene) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    PL_WORK *pl2; /* a second name for the player record (permuter): it moves the load of f00 above the f448 store */
    StgRec *actor; /* the part the intro moves (the object at f24) */

    if (func_8001DE84() != 0) {
        scene->f06 = 1;
    }
    switch (scene->f05) {
    case 0:
        pl->f09 += 1;
        scene->f05 += 1;
        break;
    case 1:
        func_8005D7C0();
        pl->fBD |= 0x20;
        scene->f06 = 0;
        scene->state = 0;
        scene->f0B = 0;
        scene->f05 += 1;
        break;
    case 2:
        func_8010301C(scene);
        func_801032A0(scene);
        if (scene->f06 == 1) {
            scene->f05 = 0;
            scene->f04 += 1;
        }
        break;
    case 3:
        if (func_8001D878() != 0) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_8012F154);
            *(u32 *)((u8 *)scene + 0xA4) = PS1_A(D_8012F3B8); /* PS1-layout: fA4..fA7 as one word */
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedPos.x = -0x200;
            pl->savedPos.z = 0x1900;
            pl->savedRot.y = 0x940;
            pl->f00 &= 0xFD;
            pl2 = pl;
            pl->savedPos.y = -1;
            pl2->savedRot.x = 0;
            pl2->savedRot.z = 0;
            pl->f448 = 0x30;
            pl2->fBD |= 0x10;
            pl->savedFix.x = (s32)((u32)pl->savedPos.x << 0x10);
            pl->savedFix.y = (s32)((u32)pl->savedPos.y << 0x10);
            pl->savedFix.z = (s32)((u32)pl2->savedPos.z << 0x10);
            actor = PS1_P(StgRec, scene->f24);
            actor->pos.x = -0x1C0;
            actor->pos.z = 0x1978;
            actor->pos.y = -1;
            actor->f54 = 0;
            actor->f56 = 0x140;
            actor->f1C = (s32)((u32)actor->pos.x << 0x10);
            actor->f20 = (u32)actor->pos.y << 0x10;
            actor->f24 = (u32)actor->pos.z << 0x10;
            actor->f58 = 0;
            scene->f07 = 0;
            scene->f05 += 1;
        }
        break;
    case 4:
        if (scene->f08 != 0xFF) {
            PS1_FN(StgFn, *(u32 *)(PS1_P(u8, *(u32 *)((u8 *)scene + 0xA4)) + 4))(scene); /* PS1-layout */
            if (scene->f06 == 1) {
                scene->f06 = 2;
                scene->f05 = 0;
                scene->f04 += 1;
            }
        } else {
            scene->f05 = 0;
            scene->f04 += 1;
        }
        break;
    default:
        func_8001F070();
        return;
    }
    func_8001EC0C();
    func_8001F070();
}

extern u8 D_800B51B9;
extern u8 D_800B526D;
void func_8003697C(void);
void func_80103768(s32);
void func_801037CC(u8 *);

/* A step of a stage object with two timed phases (f06 is the phase, f05 its step): phase 0 hands the object over (func_80031824 on the object at f28) and then finishes (as below); phases 1 and 2 each run once
 * at step 0 -- 1: func_8003697C, sound 0x76, Cd_enqueue_2(0, 1, 0), the camera block D_800B55D8..D_800B55F8 (a view -0x200, -1, 0x1900 and its fixed-point words), D_800B51B8/9 and mask 0x10
 * of D_800B526D; 2: func_8003697C, sound 0x56, Cd_enqueue_2, func_80103768(0) and func_801037CC on the player -- and then step f05; at step 1 they finish: func_80042314 on the player,
 * D_800A395C := 1, func_80039820 and f00 := 0. The `switch (f05)` in each phase is the form that matches (an `if` chain puts the compare constant and the byte in other registers). */
void func_80102E3C(StgRec *obj) {
    switch (obj->f06) {
    case 0:
        func_80031824(PS1_P(u8, obj->f28));
        goto finish;
    case 1:
        switch (obj->f05) {
        case 0:
            func_8003697C();
            func_8002EE90(0x76, 0x80);
            Cd_enqueue_2(0, 1, 0);
            *(u8 *)&D_800B51B8 = 3; /* PS1-layout: the byte before D_800B51B9; the file declares the halfword */
            D_800B51B9 = 1;
            *(s16 *)&D_800B55E8 = -0x200; /* PS1-layout: the file declares it u16, which compiles -0x200 as ori */
            D_800B55EA = -1;
            D_800B55EC = 0x1900;
            D_800B55D8 = 0xFE000000;
            D_800B55DC = 0xFFFF0000;
            D_800B55E0 = 0x19000000;
            D_800B55F0 = 0;
            D_800B55F2 = 0x940;
            D_800B55F4 = 0;
            D_800B55F8 = 0;
            D_800B526D |= 0x10;
            obj->f05 = obj->f05 + 1;
            return;
        case 1:
            goto finish;
        }
        return;
    case 2:
        switch (obj->f05) {
        case 0:
            func_8003697C();
            func_8002EE90(0x56, 0x80);
            Cd_enqueue_2(0, 1, 0);
            func_80103768(0);
            func_801037CC(D_800B51B0);
            obj->f05 = obj->f05 + 1;
            return;
        case 1:
            goto finish;
        }
        return;
    }
    return;
finish:
    func_80042314(D_800B51B0);
    D_800A395C = 1;
    func_80039820();
    obj->f00 = 0;
}

extern u16 D_800C0F96[];

/* The intro-sequence step that follows func_80102BDC's hand-over (record phase f05 = 4's handler: the counter f10 and the state f0A pick the case). MATCHING (m7-swfix15): each
 * case counts the state up itself (the `goto` into one shared increment of the FUNCTIONAL C made cc1 join the three save-position blocks' tails, which the original keeps apart),
 * and state 1 stores the position x first, as states 3 and 4 do. Equivalence test (kept): src/pc/functest/st05_func_8010301C.c. State 0 waits 0x3C frames, 1 waits for the player to face (heading below 0x400) and then saves the position (0x400, -1, 0x1900), 2 waits 0x82 frames,
 * 3 waits for the player's x below -0x1C0, 4 for the heading above 0x800, 5 steps the player record's phase, 6 waits for that phase to reach 0 and the object's f0B to be 5, then
 * sets fBD (mask 0x20 cleared, mask 0x40 set), queues the CD command 0x20000006 and steps f05. The pad halfword D_800C0F96 gets the player's pad mask of the direction the state
 * wants (f128 in state 1, f124 in 3, f12A in 4) and 0 elsewhere. */
void func_8010301C(StgRec *scene) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    D_800C0F96[0] = 0;
    switch (scene->state) {
    case 0:
        /* the counter f10 is read in each state that tests it, as the asm does (one local for both reads: 17 differing lines, 640 vs 644 B) */
        if (scene->f10 == 0x3C) {
            scene->state += 1;
        }
        break;
    case 1:
        /* the heading is read in each state that tests it, as the asm does (one local for both reads: 17 differing lines, 636 vs 644 B) */
        if ((pl->rot.y & 0xFFF) < 0x400) {
            pl->savedPos.x = 0x400;
            pl->savedPos.y = -1;
            pl->savedPos.z = 0x1900;
            pl->savedRot.y = 0x400;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->fBD |= 0x10;
            pl->savedFix.x = (s32)((u32)pl->savedPos.x << 0x10);
            pl->savedFix.y = (s32)((u32)pl->savedPos.y << 0x10);
            pl->savedFix.z = (s32)((u32)pl->savedPos.z << 0x10);
            scene->state += 1;
            break;
        }
        D_800C0F96[0] = pl->f128;
        break;
    case 2:
        D_800C0F96[0] = 0;
        if (scene->f10 == 0x82) {
            scene->state += 1;
        }
        break;
    case 3:
        if (pl->pos.x < -0x1C0) {
            pl->savedPos.x = -0x1C0;
            pl->savedPos.y = -1;
            pl->savedPos.z = 0x1900;
            pl->savedRot.y = 0x400;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->fBD |= 0x10;
            pl->savedFix.x = (s32)((u32)pl->savedPos.x << 0x10);
            pl->savedFix.y = (s32)((u32)pl->savedPos.y << 0x10);
            pl->savedFix.z = (s32)((u32)pl->savedPos.z << 0x10);
            scene->state += 1;
            break;
        }
        D_800C0F96[0] = pl->f124;
        break;
    case 4:
        if ((pl->rot.y & 0xFFF) > 0x800) {
            pl->savedPos.x = -0x1C0;
            pl->savedPos.y = -1;
            pl->savedPos.z = 0x1900;
            pl->savedRot.y = 0x800;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->fBD |= 0x10;
            pl->savedFix.x = (s32)((u32)pl->savedPos.x << 0x10);
            pl->savedFix.y = (s32)((u32)pl->savedPos.y << 0x10);
            pl->savedFix.z = (s32)((u32)pl->savedPos.z << 0x10);
            scene->state += 1;
            break;
        }
        D_800C0F96[0] = pl->f12A;
        break;
    case 5:
        pl->f09 += 1;
        scene->state += 1;
        break;
    case 6:
        if (pl->f09 == 0 && scene->f0B == 5) {
            pl->fBD = (pl->fBD & 0xDF) | 0x40;
            Cd_enqueue_4_id(0x20000006);
            scene->f05 += 1;
        }
        break;
    }
}

extern s16 D_800BBCF8[];
extern u8 D_8012EF14[0x14]; /* up to D_8012EF28 */

/* Intro move step of func_80102BDC's intro phase: on the record's frame timeline it spawns an object,
 * glides the linked intro object along two straight legs with floor-relative height adjustment, and moves
 * that object on to its next mode at set frames. */
void func_801032A0(StgRec *record) {
    StgRec *obj = PS1_P(StgRec, record->f24);
    s32 frame;

    switch (record->f0B) {
    case 0:
        if (record->f10 == 0x3C) {
            func_8001EAE8(D_8012EF14);
            record->f0B += 1;
        }
        break;
    case 1:
        frame = record->f10 - 0x3C; /* 0x20 - frame is written out in each use (cc1 shares it; a second local takes another register) */
        obj->pos.x = (frame * 0x8C + (s32)((u32)(0x20 - frame) << 10)) / 32;
        obj->pos.z = (frame * 0x1C7B + (0x20 - frame) * 0x2100) / 32;
        obj->pos.y = func_80048E6C((u8 *)obj) + (-(s32)((u32)(s32)D_800BBCF8[frame] << 9) >> 12);
        obj->f1C = (u32)(s32)obj->pos.x << 16;
        obj->f24 = (u32)(s32)obj->pos.z << 16;
        obj->f20 = (u32)(s32)obj->pos.y << 16;
        if (record->f10 == 0x5C) {
            obj->state = 0;
            obj->f09 += 1;
            record->f0B += 1;
        }
        break;
    case 2:
        frame = record->f10 - 0x5C;
        obj->pos.x = (-(frame * 0x1C0) + (0x14 - frame) * 0x8C) / 20; /* the subtrahend written first as a negation: it makes cc1 compute frame * 0x1C0 before 0x14 - frame, as the original (matching form) */
        obj->pos.z = (frame * 0x1978 + (0x14 - frame) * 0x1C7B) / 20;
        obj->pos.y = func_80048E6C((u8 *)obj);
        obj->f1C = (u32)(s32)obj->pos.x << 16;
        obj->f24 = (u32)(s32)obj->pos.z << 16;
        obj->f20 = (u32)(s32)obj->pos.y << 16;
        if (record->f10 == 0x70) {
            obj->state = 0;
            obj->f09 += 1;
            record->f0B += 1;
        }
        break;
    case 3:
        if (record->f10 == 0xE6) {
            obj->state = 0;
            obj->f09 += 1;
            record->f0B += 1;
        }
        break;
    case 4:
        if (record->f10 == 0x104) {
            record->f0B += 1;
        }
        break;
    case 5:
        break;
    }
}

/* Empty title-controller handler; returns without reading or changing state. */
void func_80103558(TitleCtl *ctl) {}


/* Handler step on f10. At 0: D_800B55F8 = 0x88, sets mask 0x02 of Player_work f00, func_80103768(1). At f10 0x14, 0x32, 0x50
   func_80103768(2); at 0x28, 0x46, 0x64 func_80103768(1). Every call: func_801037CC(Player_work). */
void func_80103560(TitleCtl *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (obj->f10 == 0) {
        D_800B55F8 = 0x88;
        pl->f00 |= 2;
        func_80103768(1);
    }
    if (obj->f10 == 0x14 || obj->f10 == 0x32 || obj->f10 == 0x50) {
        func_80103768(2);
    } else if (obj->f10 == 0x28 || obj->f10 == 0x46 || obj->f10 == 0x64) {
        func_80103768(1);
    }
    func_801037CC((u8 *)pl);
}

void func_80103744(StgRec *rec);

/* Handler step; only at f10 == 0: D_800B5318 and D_800B5319 = 0, clears mask 0x02 of Player_work f00, func_80103744 on this
   record. */
void func_80103610(TitleCtl *hdr) {
    StgRec *obj = (StgRec *)hdr;
    if (obj->f10 == 0) {
        D_800B5318 = 0;
        D_800B5319 = 0;
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
        func_80103744(obj);
    }
}

void func_80031988(u8 *arg0);
u8 *func_8001EAE8(u8 *arg0);
extern u8 D_800A3B40[];
extern u8 D_8012EF28[0x14];

/* Handler step; only at f10 == 0: func_80031988 on each of the 0x40 entries of 0x48 bytes starting at D_800A3B40, then
   func_8001EAE8(D_8012EF28). */
void func_80103660(TitleCtl *h) {
    u8 *entry;
    s32 entry_index;

    entry_index = 0;
    if (((StgRec *)h)->f10 == 0) {
        entry = D_800A3B40;
        do {
            func_80031988(entry);
            entry_index += 1;
            entry += 0x48;
        } while (entry_index < 0x40);
        func_8001EAE8(D_8012EF28);
    }
}

u8 *func_8001EAE8(u8 *arg0);
extern u8 D_8012EF3C[];

/* Handler step: func_80103744 on this record at f10 == 0; when f07 == 1, func_8001EAE8(D_8012EF3C) and f07 = 2. */
void func_801036C8(TitleCtl *hdr) {
    if (((StgRec *)hdr)->f10 == 0) {
        func_80103744((StgRec *)hdr);
    }
    if (((StgRec *)hdr)->f07 == 1) {
        func_8001EAE8(D_8012EF3C);
        ((StgRec *)hdr)->f07 = ((StgRec *)hdr)->f07 + 1;
    }
}

/* Empty title-controller handler; returns without reading or changing state. */
void func_80103734(TitleCtl *ctl) {}

/* Empty title-controller handler; returns without reading or changing state. */
void func_8010373C(TitleCtl *ctl) {}

/* Steps the byte f08 of the object whose address is f24 and zeroes its f09. */
void func_80103744(StgRec *rec) {
    PS1_P(StgRec, rec->f24)->f08 += 1;
    PS1_P(StgRec, rec->f24)->f09 = 0;
}


typedef struct {
    u16 cur;        /* 0x00 */
    u16 prev;       /* 0x02, also the global D_80137E02 */
    s16 idx;        /* 0x04, also the global D_80137E04 */
    u16 f06;        /* 0x06 */
    u16 f08;        /* 0x08 */
    s16 idx2;       /* 0x0A */
    u32 tab;        /* 0x0C PS1 address of a s16 table, also the global D_80137E0C */
    u32 tab2;       /* 0x10 PS1 address of a u16 table */
} StgCursor;
PS1_LAYOUT(StgCursor, 0x14);

extern StgCursor D_80137E00;
extern u16 D_80137E02;
extern s16 D_80137E04;
extern u32 D_80137E0C;
extern u32 D_8012F43C[];
extern u32 D_8012F448[];
extern s16 D_80137E06;
extern s16 D_80137E08;
extern s16 D_80137E0A;
extern u32 D_80137E10;

/* Resets the cursor block at D_80137E00 (halfwords at E00, E02, E04, E06, E08, E0A = 0) and points its two tables at entry table_index
   of the pointer tables D_8012F43C (-> D_80137E0C) and D_8012F448 (-> D_80137E10). */
void func_80103768(s32 table_index) {
    s32 off = table_index * 4; /* byte offset computed first and used for both table reads: D_...[table_index] hoists the loads above the stores */

    D_80137E04 = 0;
    D_80137E02 = 0;
    D_80137E00.cur = 0;
    D_80137E0A = 0;
    D_80137E08 = 0;
    D_80137E06 = 0;
    D_80137E0C = *(u32 *)((u8 *)D_8012F43C + off);
    D_80137E10 = *(u32 *)((u8 *)D_8012F448 + off);
}


/* Steps the two cursors of the D_80137E00 block, one per table (D_80137E0C with index D_80137E04, D_80137E10 with index
   E0A). Each looks at the halfword after the current entry: 0x3FFF keeps the index, 0x7FFF resets it to 0, anything else
   advances it. The new current values (cur, f06) are written to record_bytes bytes +0x168 and +0x169; the previous ones are kept in
   E02 and f08. */
void func_801037CC(u8 *record_bytes) {
    StgCursor *c = &D_80137E00;
    s16 primary_marker;
    s16 secondary_marker;

    D_80137E02 = c->cur;
    primary_marker = (PS1_P(s16, D_80137E0C) + D_80137E04)[1];
    if (primary_marker != 0x3FFF) {
        if (primary_marker == 0x7FFF) {
            D_80137E04 = 0;
        } else {
            D_80137E04 += 1;
        }
    }
    c->cur = PS1_P(u16, c->tab)[c->idx];
    c->f08 = c->f06;
    /* NEEDED (formlint): reread `c->tab2` x2 cached in a new local of the field's own type: 11 differing lines. */
    secondary_marker = (PS1_P(s16, c->tab2) + c->idx2)[1];
    if (secondary_marker != 0x3FFF) {
        if (secondary_marker == 0x7FFF) {
            c->idx2 = 0;
        } else {
            c->idx2 = (s16) (c->idx2 + 1);
        }
    }
    c->f06 = PS1_P(u16, c->tab2)[c->idx2];
    /* PS1-layout: record views use the explicit byte offsets below. */
    record_bytes[0x168] = (u8) c->cur;
    /* PS1-layout: record views use the explicit byte offsets below. */
    record_bytes[0x169] = (u8) c->f06;
}

void func_8001DCD0(u32 n);

/* Per-frame function, switch on f06. 0: once func_80042238(Player_work) is nonzero, func_8001F1DC, f06 = 1 and falls into 1.
   1: Player_work kind = 3, f09 = 1, mask 0x10 of fBD set, saved pos/fix/rot copied from the current pos/fix/rot,
   f448 = 0x35, func_8001DCD0(0x60A), f0C = 0x2D, f06 = 2, func_8005D7C0, func_80053A08(0, 0x28).
   2: when D_80098A58 >= 0, f06 = 3. 3: func_80042314(Player_work), this record's f00 = 0, func_8001DA8C(0x620) and (0x52D). */
void func_801038C4(TitleCtl *ctl) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (ctl->f06) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            func_8001F1DC();
            ctl->f06 += 1;
        case 1:
            pl->kind = 3;
            pl->f09 = 1;
            pl->fBD |= 0x10;
            pl->savedPos = pl->pos;
            pl->savedFix = pl->fix;
            pl->savedRot = pl->rot;
            pl->f448 = 0x35;
            func_8001DCD0(0x60A);
            ctl->f0C = 0x2D;
            ctl->f06 += 1;
            func_8005D7C0();
            func_80053A08(0, 0x28);
            return;
        }
        return;
    case 2:
        if ((s32)D_80098A58 >= 0) {
            ctl->f06 += 1;
            return;
        }
        break;
    case 3:
        func_80042314((u8 *)pl);
        ctl->f00 = 0;
        func_8001DA8C(0x620);
        func_8001DA8C(0x52D);
        break;
    }
}

/* An 8-entry table of 12-byte object slots at D_80137E18: the flag byte, bit 0 = live, and the address of the slot's per-frame code (PS1-layout). */
typedef struct {
    u8 flags;
    u8 pad1[3];
    u32 fn;
    u8 pad8[4];
} ObjSlot;
PS1_LAYOUT(ObjSlot, 12);
typedef void SlotFn(ObjSlot *);
extern ObjSlot D_80137E18[8];
extern u32 D_8012F458[];

/* The title screen's per-frame step: the handler of the controller's state D_8012F458[c->state], then the code of every live slot of D_80137E18 (called with the
 * slot), then func_8001DCD0 on the four flags 0x619..0x61C. */
void func_80103A58(TitleCtl *c) {
    ObjSlot *s;

    PS1_FN(TitleFn, D_8012F458[c->state])(c);
    for (s = D_80137E18; s < D_80137E18 + 8; s++) {
        if (s->flags & 1) {
            PS1_FN(SlotFn, s->fn)(s);
        }
    }
    func_8001DCD0(0x619);
    func_8001DCD0(0x61A);
    func_8001DCD0(0x61B);
    func_8001DCD0(0x61C);
}

extern u32 D_800BC7F0;
extern s8 D_800C1B11;
extern u32 D_80130224[], D_801302AC[];
void func_8001E6C0(s32, s32, s32);
void func_8001F158(void);
void func_80063BA8(void);
void func_8001B314(void);
/* Runs the object calls that were queued: D_8012F454 is a bit mask (bit 31 is slot 0) of slots of the record table D_80138038 whose object has a pending call. For each set bit the object's kind
 * (func_8002FE74 of its type byte f01) is 0x20 or 0x60: both set f08 = 2 and call a handler of a scratchpad table (0x58: two levels, indexed by f02 and f04; 0x60: one level, by f02) with the
 * record, and the bit is cleared. The loop ends when the mask is empty. */
void func_80105D08(void);
void func_8010602C(s32, s32);
void func_80106074(s32);
void func_80106098(void);

/* A state handler of the title controller's table (D_8012F458). Matching: the player record's address is a local (`player`, held in s1 for
 * the whole function; with D_800B51B0 written at each use, the FUNCTIONAL form: 62 differing lines, 888 vs 856 B); the switch's table
 * jtbl_801000CC is this object's .rodata since m7-ovljtbl. Equivalence test (kept): src/pc/functest/st05_Stg_step_title_continue.c. The Continue
 * path runs 0 (the player's record is in), 1..2 (the CD and the flag 0x60F), 3 (the callback record answers 9), 4 (a 30-frame wait),
 * 5 (the player's start vectors) and 6 (the last set-up), 7 (back to the stage); after the switch the callback record's per-frame code runs
 * in states 1..4 and, in states 2..4, a finished CD read (func_8001DE84) ends in state 5. */
/* Run the Downtown Continue scene while the title controller owns the player.
 * Install the scene callbacks, wait for the CD and event flag,
 * then set the player's entry position and release control. */
void Stg_step_title_continue(TitleCtl *controller) {
    PL_WORK *player = (PL_WORK *)D_800B51B0;

    switch (controller->f06) {
    case 0:
        if (func_80042238((u8 *)player) != 0) {
            func_8001F1DC();
            func_8001E6C0(0, 0, 0);
            D_800BC7F0 = PS1_A(D_801302AC);
            controller->cb = PS1_A(D_80130224);
            func_80105C18(3);
            func_80106098();
            func_8010602C(0, 4);
            func_8010602C(1, 5);
            func_8010602C(2, 6);
            func_8010602C(3, 7);
            controller->f06++;
        }
        break;
    case 1:
        if (D_800C1B11 == 2) {
            controller->f06++;
            func_8001DA8C(0x60C);
        }
        break;
    case 2:
        if (Sce_flag_test(0x60F) != 0) {
            func_8001A008(3, 0, 0);
            func_80106074(0);
            func_80106074(1);
            func_80106074(2);
            func_80106074(3);
            func_8010602C(0, 8);
            func_8001DCD0(0x60F);
            func_80105D08();
            func_80105C18(4);
            controller->f06++;
            func_8001F158();
        }
        break;
    case 3:
        if (PS1_P(u8, controller->cb)[1] == 9) {
            func_8001DA8C(0x607);
            controller->f06++;
        }
        break;
    case 4:
        if (Sce_flag_test(0x60F) != 0) {
            func_8001DCD0(0x60F);
            controller->f0C = 0x1E;
            controller->f06++;
        }
        break;
    case 5:
        if (--controller->f0C == 0) {
            controller->f06++;
            D_800A395C = 1;
            func_80105F2C(3);
            func_80105F2C(4);
            func_80105F2C(5);
            func_80105D08();
            player->savedFix.x = 0x03F80000;
            player->savedFix.y = 0xFFFF0000;
            player->savedFix.z = 0x1DA30000;
            func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
            player->savedRot.x = 0;
            player->savedRot.y = 0x800;
            player->savedRot.z = 0;
            player->f448 = 0;
            func_80106098();
        }
        break;
    case 6:
        func_80105C18(5);
        controller->f06++;
        break;
    case 7:
        func_80053A08(0, 4);
        controller->f00 = 0;
        func_80042314((u8 *)player);
        func_8001DA8C(9);
        break;
    }
    if (controller->f06 != 0 && controller->f06 < 5) {
        if (PS1_P(u8, controller->cb)[0] != 0xFF) {
            PS1_FN(TitleFn, PS1_P(u32, controller->cb)[1])(controller);
        }
    }
    if ((u8)(controller->f06 - 2) < 3) {
        if (func_8001DE84() != 0) {
            func_8001DCD0(0x60F);
            Moji_work_stop_all();
            func_80063BA8();
            Cd_enqueue_2(0, 1, 0);
            func_8001B314();
            controller->f06 = 5;
            controller->f0C = 1;
        }
    }
}

/* A step record with a state byte at 0x02 and a countdown halfword at 0x08 (PS1-layout: overlaps the other record types' fields, so it is its own type). */
typedef struct {
    u8 pad0[0x2];
    s8 state;       /* 0x02 */
    u8 pad3[0x5];
    s16 timer;      /* 0x08 */
} StepTimer;
PS1_LAYOUT(StepTimer, 0xA);

/* Per-frame function, switch on the state (timer counts down). 0: Player_work saved fix = (0x03F80000, 0xFFFF0000,
   0x17EA0000), func_80030150 converts it into the saved pos, saved rot.y = 0x800, f448 = 1, timer = 0xA0. 1: timer 0xA0 frames,
   then state 2 with the timer reloaded to 0xA0. 2: func_8002FF34(Player_work, 0x200, 0, 0) on every frame except the one where
   the timer reaches 0x7C: there state 3, f448 = 0x30 and it falls into 3 (the timer counts down once more). 3: at timer 0x64
   state 4, f448 = 0xC and it falls into 4. 4: func_8002FF34(Player_work, 0x50, 0, 0) on every frame except the one at timer
   0x1E: there state 5, f448 = 0x30 and func_8010602C(1, 9). 5: nothing. */
void func_80103E68(StgHdlRec *h) {
    StepTimer *sequence = (StepTimer *)h; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (sequence->state) {
    case 0:
        pl->savedFix.x = 0x03F80000;
        pl->savedFix.y = 0xFFFF0000;
        pl->savedFix.z = 0x17EA0000;
        func_80030150(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values);
        pl->savedRot.y = 0x800;
        pl->f448 = 1;
        sequence->timer = 0xA0;
        sequence->state += 1;
        return;
    case 1:
        sequence->timer -= 1;
        if (sequence->timer == 0) {
            sequence->timer = 0xA0;
            sequence->state += 1;
        }
    default:
        return;
    case 2:
        sequence->timer -= 1;
        if (sequence->timer != 0x7C) {
            func_8002FF34(pl, 0x200, 0, 0);
            return;
        }
        sequence->state += 1;
        pl->f448 = 0x30;
    case 3:
        sequence->timer -= 1;
        if (sequence->timer == 0x64) {
            sequence->state += 1;
            pl->f448 = 0xC;
        case 4:
            sequence->timer -= 1;
            if (sequence->timer == 0x1E) {
                sequence->state += 1;
                pl->f448 = 0x30;
                func_8010602C(1, 9);
                return;
            }
            func_8002FF34(pl, 0x50, 0, 0);
        }
        break;
    case 5:
        break;
    }
}

/* The handler record as St05_step_flag_608 and St05_step_flag_609 sees it (PS1-layout: overlaps StgRec's f02/f08 bytes, so it is its own type): a step byte and a halfword timer. */
typedef struct {
    u8 pad0[0x2];
    s8 step;        /* 0x02 */
    u8 pad3[0x5];
    u16 timer;      /* 0x08 */
} StgStepRec;
PS1_LAYOUT(StgStepRec, 0xA);

extern u32 D_8013804C;
extern u32 D_8013803C;
extern u32 D_80138044;
extern u32 D_80138040;
extern u32 D_80138038[];

/* Per-frame function, switch on step (timer counts down). 0: D_8013804C record f0F |= 8, timer 0x23. 1: at 0 func_8001F158,
   func_8010602C(2, 0xA). 2: when Sce_flag_test(0x607) is set, func_8001DCD0(0x607), D_8013804C f0F |= 0x10, timer 0x10.
   3: at 0 the D_80138038[0] record gets state 1, pos/fix copied from the D_8013804C record with pos.y lowered by 0x18C (fix.y
   follows), f56 = func_80031198(its pos, Player_work pos); timer 0x10. 4: at 0 func_80053A08(0, 0). 5: once mask 0x08000000
   of D_80098A58 is clear, func_8001F158 and func_8001DA8C(0x608). 6: when Sce_flag_test(0x607) is set, D_80138038[0] state = 4,
   D_8013804C f0F |= 0x10, func_80106074(1). */
void func_80104000(StgHdlRec *h) {
    StgStepRec *step_record = (StgStepRec *)h; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *s0;

    switch (step_record->step) {
    case 0:
        PS1_P(StgRec, D_8013804C)->f0F |= 8;
        step_record->timer = 0x23;
        step_record->step++;
        break;
    case 1:
        step_record->timer--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if ((s16)step_record->timer == 0) { /* signed test: the original compares the shifted halfword, not a masked one */
            func_8001F158();
            func_8010602C(2, 0xA);
            step_record->step++;
        }
        break;
    case 2:
        if (Sce_flag_test(0x607) != 0) {
            func_8001DCD0(0x607);
            PS1_P(StgRec, D_8013804C)->f0F |= 0x10;
            step_record->timer = 0x10;
            step_record->step++;
        }
        break;
    case 3:
        step_record->timer--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if ((s16)step_record->timer == 0) { /* signed test: the original compares the shifted halfword, not a masked one */
            StgMove *src;
            StgMove *dst;
            s0 = PS1_P(StgRec, D_80138038[0]);
            src = PS1_P(StgMove, D_8013804C);
            dst = (StgMove *)s0; /* PS1-layout: the motion block of the record */
            s0->state = 1;
            dst->pos = src->pos;
            dst->fix = src->fix;
            dst->pos.y -= 0x18C;
            dst->fix.y = (u32)(s32)dst->pos.y << 0x10;
            s0->f56 = func_80031198((SVECTOR *)&dst->pos, (SVECTOR *)&pl->pos);
            step_record->timer = 0x10;
            step_record->step++;
        }
        break;
    case 4:
        step_record->timer--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if ((s16)step_record->timer == 0) { /* signed test: the original compares the shifted halfword, not a masked one */
            func_80053A08(0, 0);
            step_record->step++;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            func_8001DA8C(0x608);
            step_record->step++;
        }
        break;
    case 6:
        if (Sce_flag_test(0x607) != 0) {
            PS1_P(StgRec, D_80138038[0])->state = 4;
            PS1_P(StgRec, D_8013804C)->f0F |= 0x10;
            func_80106074(1);
        }
        break;
    }
}

/* StgRec 0x1C..0x2B, four words copied as one block (matching form: separate field stores schedule differently). */
typedef struct {
    s32 w[4];
} StgWords4;
PS1_LAYOUT(StgWords4, 0x10);

/* Per-frame function, switch on step (timer counts down); same shape as func_80104000 with the D_80138044 record as source and
   the D_8013803C record as target. 0: timer 0xF and falls into 1. 1: at 0 D_80138044 f0F |= 8 and timer 0x14. 2: at 0 func_8001F158,
   func_8010602C(3, 0xB). 3: when Sce_flag_test(0x608) is set, func_8001DCD0(0x608), D_80138044 f0F |= 0x10, timer 0x10.
   4: at 0 the D_8013803C record gets state 1, pos and the words f1C..f28 copied from D_80138044, pos.y lowered by 0x18C
   (f20 follows), f56 = func_80031198(its pos, Player_work pos); timer 0x10. 5: at 0 func_80053A08(0, 1). 6: once mask
   0x08000000 of D_80098A58 is clear, func_8001F158 and func_8001DA8C(0x609). 7: when Sce_flag_test(0x608) is set, timer 0xA.
   8: at 0 D_8013803C state = 4, D_80138044 f0F |= 0x10, func_80106074(2). */
void func_80104250(StgHdlRec *h) {
    StgStepRec *step_record = (StgStepRec *)h; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *dst;
    StgRec *src;
    /* NEEDED (formlint): local `t`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `t`: u16 -> s32: 1 differing line. */
    u16 t; /* the timer test as (t << 16) == 0 on a copy: a plain u16 compare compiles to andi instead of sll (matching form) */

    switch (step_record->step) {
    case 0:
        step_record->timer = 0xF;
        step_record->step = step_record->step + 1;
        /* fallthrough */
    case 1:
        t = step_record->timer - 1;
        step_record->timer = t;
        if (((u32)t << 16) == 0) {
            PS1_P(StgRec, D_80138044)->f0F |= 8;
            step_record->timer = 0x14;
            step_record->step = step_record->step + 1;
        }
        break;
    case 2:
        t = step_record->timer - 1;
        step_record->timer = t;
        if (((u32)t << 16) == 0) {
            func_8001F158();
            func_8010602C(3, 0xB);
            step_record->step = step_record->step + 1;
        }
        break;
    case 3:
        if (Sce_flag_test(0x608) != 0) {
            func_8001DCD0(0x608);
            PS1_P(StgRec, D_80138044)->f0F |= 0x10;
            step_record->timer = 0x10;
            step_record->step = step_record->step + 1;
        }
        break;
    case 4:
        t = step_record->timer - 1;
        step_record->timer = t;
        if (((u32)t << 16) == 0) {
            dst = PS1_P(StgRec, D_8013803C);
            src = PS1_P(StgRec, D_80138044);
            dst->state = 1;
            dst->pos = src->pos;
            *(StgWords4 *)((u8 *)dst + 0x1C) = *(StgWords4 *)((u8 *)src + 0x1C); /* PS1-layout: f1C..f28 as one block move */
            t = dst->pos.y - 0x18C;
            dst->pos.y = t;
            dst->f20 = (u32)t << 16;
            dst->f56 = func_80031198((SVECTOR *)&dst->pos, (SVECTOR *)&pl->pos);
            step_record->timer = 0x10;
            step_record->step = step_record->step + 1;
        }
        break;
    case 5:
        t = step_record->timer - 1;
        step_record->timer = t;
        if (((u32)t << 16) == 0) {
            func_80053A08(0, 1);
            step_record->step = step_record->step + 1;
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            func_8001DA8C(0x609);
            step_record->step = step_record->step + 1;
        }
        break;
    case 7:
        if (Sce_flag_test(0x608) != 0) {
            step_record->timer = 0xA;
            step_record->step = step_record->step + 1;
        }
        break;
    case 8:
        t = step_record->timer - 1;
        step_record->timer = t;
        if (((u32)t << 16) == 0) {
            PS1_P(StgRec, D_8013803C)->state = 4;
            PS1_P(StgRec, D_80138044)->f0F |= 0x10;
            func_80106074(2);
        }
        break;
    }
}

extern u32 D_80138048;

/* Per-frame function, switch on step (timer counts down); third of the func_80104000 / func_80104250 series, source record
   D_80138048, target record D_80138040. 0: source f0F |= 8. 1: when Sce_flag_test(0x609) is set, func_8001DCD0(0x609), source
   f0F |= 0x10, timer 0x10. 2: at 0 the target gets state 1, pos/fix copied from the source with pos.y lowered by 0x18C,
   f56 = func_80031198(its pos, Player_work pos); timer 0x10. 3: at 0 func_80053A08(0, 2). 4: once mask 0x08000000 of D_80098A58
   is clear, func_8001F158 and func_80053A08(0, 3). 5: same condition, func_8001DA8C(0x607), (0x608), (0x609). 6: when
   Sce_flag_test(0x609) is set, timer 0xF. 7: at 0 target state = 4, source f0F |= 0x10, func_80106074(3), func_8001DA8C(0x60F). */
void func_801044F4(StgHdlRec *h) {
    StgStepRec *step_record = (StgStepRec *)h; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *dst;

    switch (step_record->step) {
    case 0:
        PS1_P(StgRec, D_80138048)->f0F |= 8;
        step_record->step++;
        break;
    case 1:
        if (Sce_flag_test(0x609) != 0) {
            func_8001DCD0(0x609);
            PS1_P(StgRec, D_80138048)->f0F |= 0x10;
            step_record->timer = 0x10;
            step_record->step++;
        }
        break;
    case 2:
        step_record->timer--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if ((s16)step_record->timer == 0) { /* signed test: the original compares the shifted halfword, not a masked one */
            StgMove *src;
            StgMove *mv;
            dst = PS1_P(StgRec, D_80138040);
            src = PS1_P(StgMove, D_80138048);
            mv = (StgMove *)dst; /* PS1-layout: the motion block of the record */
            dst->state = 1;
            mv->pos = src->pos;
            mv->fix = src->fix;
            mv->pos.y -= 0x18C;
            mv->fix.y = (u32)(s32)mv->pos.y << 0x10;
            dst->f56 = func_80031198((SVECTOR *)&mv->pos, (SVECTOR *)&pl->pos);
            step_record->timer = 0x10;
            step_record->step++;
        }
        break;
    case 3:
        step_record->timer--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if ((s16)step_record->timer == 0) { /* signed test: the original compares the shifted halfword, not a masked one */
            func_80053A08(0, 2);
            step_record->step++;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            func_80053A08(0, 3);
            step_record->step++;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001DA8C(0x607);
            func_8001DA8C(0x608);
            func_8001DA8C(0x609);
            step_record->step++;
        }
        break;
    case 6:
        if (Sce_flag_test(0x609) != 0) {
            step_record->timer = 0xF;
            step_record->step++;
        }
        break;
    case 7:
        step_record->timer--;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 1 differing line. */
        if ((s16)step_record->timer == 0) { /* signed test: the original compares the shifted halfword, not a masked one */
            PS1_P(StgRec, D_80138040)->state = 4;
            PS1_P(StgRec, D_80138048)->f0F |= 0x10;
            func_80106074(3);
            func_8001DA8C(0x60F);
        }
        break;
    }
}

/* A handler of the table D_80130638 (index 4: the title controller's state 0 gives the slots 0..3 the handlers 4..7 through func_8010602C), so a per-frame step of a stage object slot; it is the
 * stop behind the SUPPORT screen's "Leave". A scripted scene of the player in sixteen steps (rec->state, with the halfword countdown rec->timer): steps 0 and 1 place him (kind 3, f09 1, the saved
 * position 0x1602, -1, 0xF9C1 as 16.16 words that func_80030150 converts to the saved pos, fBD |= 0x10, direction 0x800, pose f448 0x30); step 2 waits for the scene flag 0x60A, clears it and holds the pose 0xC for 12
 * frames; step 3 counts them down (calling the player's per-frame step func_8002FF34 with 0x50 on every call, also on the last one), and when they run out sets the pose 0x30 and starts the text 8; step 4 sets the pose 0x32 whenever mask 0x200000 of D_80098A58 is set
 * and goes on (func_8001F158) once mask 0x08000000 of it is clear and fA7 < 0; step 5 sets the saved position to 0x1602, -1, 0xFA61 and the direction to 0x6D0 and sets the flags 0x60B and 0x60D; steps 6, 8 and 10 wait for the flag 0x60A and start the texts 0xB, 0xD
 * and 0x17, steps 7, 9 and 11 set the pose 0x32 whenever mask 0x200000 of D_80098A58 is set, wait for its mask 0x08000000 to be clear and set the flag 0x60C, 0x60B and 0x60B; step 12 waits for 0x60A again (pose 0xD, 12 frames); step 13 turns him by -0x30 per frame, then
 * sets the flags 0x60B..0x60D, the pose 1 and 0x6C frames and falls into 14; step 14 runs them (func_8002FF34 with 0x200) and then falls into 15; step 15 runs 0x5A more frames turning him by +0xA per frame (func_8002FF34 with 0x200 too). Later steps do nothing. */
/* Place the player for the raid intro, then step its poses, dialogue and timed movement.
 * Also runs from the title controller's four-slot scene setup. */
void Stg_step_raid_intro_player(StgHdlRec *handler) {
    StepTimer *step = (StepTimer *)handler; /* PS1-layout */
    PL_WORK *player = (PL_WORK *)D_800B51B0;

    switch (step->state) {
    case 0:
        step->state += 1;
        /* fallthrough */
    case 1:
        player->kind = 3;
        player->f09 = 1;
        player->savedFix.x = 0x16020000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0xF9C10000;
        player->fBD |= 0x10;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x800;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->f448 = 0x30;
        step->state += 1;
        return;
    case 2:
        if (Sce_flag_test(0x60A) != 0) {
            func_8001DCD0(0x60A);
            player->f448 = 0xC;
            step->timer = 0xC;
            step->state += 1;
        }
        return;
    case 3:
        step->timer -= 1;
        if (step->timer == 0) {
            player->f448 = 0x30;
            func_80053A08(0, 8);
            step->state += 1;
        }
        func_8002FF34(player, 0x50, 0, 0);
        return;
    case 4:
        if (D_80098A58 & 0x200000) {
            player->f448 = 0x32;
        }
        if (!(D_80098A58 & 0x08000000) && player->fA7 < 0) {
            func_8001F158();
            step->state += 1;
        }
        return;
    case 5:
        player->savedFix.x = 0x16020000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0xFA610000;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x6D0;
        func_8001DA8C(0x60B);
        func_8001DA8C(0x60D);
        step->state += 1;
        return;
    case 6:
        if (Sce_flag_test(0x60A) != 0) {
            func_8001DCD0(0x60A);
            func_80053A08(0, 0xB);
            step->state += 1;
        }
        return;
    case 7:
        if (D_80098A58 & 0x200000) {
            player->f448 = 0x32;
        }
        if (!(D_80098A58 & 0x08000000)) {
            func_8001DA8C(0x60C);
            step->state += 1;
        }
        return;
    case 8:
        if (Sce_flag_test(0x60A) != 0) {
            func_8001DCD0(0x60A);
            func_80053A08(0, 0xD);
            step->state += 1;
        }
        return;
    case 9:
        if (D_80098A58 & 0x200000) {
            player->f448 = 0x32;
        }
        if (!(D_80098A58 & 0x08000000)) {
            func_8001DA8C(0x60B);
            step->state += 1;
        }
        return;
    case 10:
        if (Sce_flag_test(0x60A) != 0) {
            func_8001DCD0(0x60A);
            func_80053A08(0, 0x17);
            step->state += 1;
        }
        return;
    case 11:
        if (D_80098A58 & 0x200000) {
            player->f448 = 0x32;
        }
        if (!(D_80098A58 & 0x08000000)) {
            func_8001DA8C(0x60B);
            step->state += 1;
        }
        return;
    case 12:
        if (Sce_flag_test(0x60A) != 0) {
            player->f448 = 0xD;
            step->timer = 0xC;
            func_8001DCD0(0x60A);
            step->state += 1;
        }
        return;
    case 13:
        step->timer -= 1;
        if (step->timer != 0) {
            player->savedRot.y = (player->savedRot.y - 0x30) & 0xFFF;
            return;
        }
        func_8001DA8C(0x60B);
        player->f448 = 1;
        step->timer = 0x6C;
        step->state += 1;
        func_8001DA8C(0x60C);
        func_8001DA8C(0x60D);
        /* fallthrough */
    case 14:
        step->timer -= 1;
        if (step->timer != 0) {
            func_8002FF34(player, 0x200, 0, 0);
            return;
        }
        step->timer = 0x5A;
        step->state += 1;
        /* fallthrough */
    case 15:
        step->timer -= 1;
        if (step->timer == 0) {
            step->state += 1;
            return;
        }
        player->savedRot.y = (player->savedRot.y + 0xA) & 0xFFF;
        func_8002FF34(player, 0x200, 0, 0);
        return;
    case 16:
    default:
        return;
    }
}


/* Per-frame function, switch on f02 (advanced by one per step). Acts on the D_80138038[0] record s0: each step waits for
   Sce_flag_test(0x60B) (steps 0, 2, 3, 5, 8) or for mask 0x08000000 of D_80098A58 to clear (steps 1, 4, 7; step 6 needs it clear and
   Sce_flag_test(0x61F) set), then (except in steps 2 and 7) sets s0 f09 and clears s0 f0A/f0B (0: f09 = 1, func_8001DCD0(0x60B), func_80053A08(0, 6); 1: f09 = 0, func_8001F158,
   func_8001DA8C(0x60C) and (0x60D); 2: s0 f56 = 0xE08, func_8001DCD0(0x60B); 3: f09 = 4, func_8001DCD0(0x60B),
   func_80053A08(0, 0x16); 4: f09 = 0, func_8001DA8C(0x60A); 5: f09 = 2, func_8001DCD0 of 0x60B, 0x619, 0x61F,
   func_80053A08(0, 0x18); 6: f09 = 3, func_80053A08(0, 0x19), func_8001DCD0(0x61F); 7: func_8001DA8C(0x60A) and (0x60C);
   8: f09 = 5; 9: nothing). */
void func_80104BD0(StgHdlRec *h) {
    StgRec *obj = (StgRec *)h; /* PS1-layout */
    StgRec *s0 = PS1_P(StgRec, D_80138038[0]);

    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    switch ((s8)obj->f02) {
    case 0:
        if (Sce_flag_test(0x60B) != 0) {
            s0->f09 = 1;
            STG_SET_BYTE_PAIR(s0->state, s0->f0B, 0, 0);
            func_8001DCD0(0x60B);
            func_80053A08(0, 6);
            obj->f02++;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            s0->f09 = 0;
            STG_SET_BYTE_PAIR(s0->state, s0->f0B, 0, 0);
            func_8001F158();
            func_8001DA8C(0x60C);
            func_8001DA8C(0x60D);
            obj->f02++;
        }
        break;
    case 2:
        if (Sce_flag_test(0x60B) != 0) {
            s0->f56 = 0xE08;
            func_8001DCD0(0x60B);
            obj->f02++;
        }
        break;
    case 3:
        if (Sce_flag_test(0x60B) != 0) {
            s0->f09 = 4;
            STG_SET_BYTE_PAIR(s0->state, s0->f0B, 0, 0);
            func_8001DCD0(0x60B);
            func_80053A08(0, 0x16);
            obj->f02++;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            s0->f09 = 0;
            STG_SET_BYTE_PAIR(s0->state, s0->f0B, 0, 0);
            func_8001DA8C(0x60A);
            obj->f02++;
        }
        break;
    case 5:
        if (Sce_flag_test(0x60B) != 0) {
            s0->f09 = 2;
            STG_SET_BYTE_PAIR(s0->state, s0->f0B, 0, 0);
            func_8001DCD0(0x60B);
            func_8001DCD0(0x619);
            func_8001DCD0(0x61F);
            func_80053A08(0, 0x18);
            obj->f02++;
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000) && Sce_flag_test(0x61F) != 0) {
            s0->f09 = 3;
            STG_SET_BYTE_PAIR(s0->state, s0->f0B, 0, 0);
            func_80053A08(0, 0x19);
            func_8001DCD0(0x61F);
            obj->f02++;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001DA8C(0x60A);
            func_8001DA8C(0x60C);
            obj->f02++;
        }
        break;
    case 8:
        if (Sce_flag_test(0x60B) != 0) {
            s0->f09 = 5;
            STG_SET_BYTE_PAIR(s0->state, s0->f0B, 0, 0);
            obj->f02++;
        }
        break;
    case 9:
        break;
    }
}

/* Per-frame function, switch on f2 (advanced by one per step). Acts on the D_8013803C record cb: each step waits for
   Sce_flag_test(0x60C) (steps 1, 3, 4, 6) or for mask 0x08000000 of D_80098A58 to clear (2, 5, 7) and sets cb f09 and clears
   cb f0A/f0B. 1: f09 = 1, func_8001DCD0(0x60C), func_80053A08(0, 7). 2: f09 = 0, func_8001DA8C(0x60B). 3: f09 = 2, f0C halfword
   = 0x20, mask 0x02 of f0F cleared, func_8001DCD0(0x60C). 4: f09 = 2, f0C halfword = 0x800, mask 0x02 of f0F set, func_8001DCD0(0x60C),
   func_80053A08(0, 0xC). 5: f09 = 0, func_8001DA8C(0x60A). 6: f09 = 2, f0C halfword = 0x20, mask 0x02 of f0F set,
   func_8001DCD0(0x60C), func_80053A08(0, 0xE). 7: f09 = 2, f0C halfword = 0x20, mask 0x02 of f0F cleared, func_8001DA8C(0x61D).
   0 and 8: only step 0 advances. */
void func_80104E08(StgHdlRec *h) {
    StgFx *effect = (StgFx *)h; /* PS1-layout */
    TitleCtl *cb = PS1_P(TitleCtl, D_8013803C);

    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    switch ((s8)effect->f2) {
    case 0:
        effect->f2++;
        break;
    case 1:
        if (Sce_flag_test(0x60C) != 0) {
            cb->f09 = 1;
            STG_SET_BYTE_PAIR(cb->f0A, cb->f0B, 0, 0);
            func_8001DCD0(0x60C);
            func_80053A08(0, 7);
            effect->f2++;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            cb->f09 = 0;
            STG_SET_BYTE_PAIR(cb->f0A, cb->f0B, 0, 0);
            func_8001DA8C(0x60B);
            effect->f2++;
        }
        break;
    case 3:
        if (Sce_flag_test(0x60C) != 0) {
            cb->f09 = 2;
            STG_SET_BYTE_PAIR(cb->f0A, cb->f0B, 0, 0);
            *(u16 *)((u8 *)cb + 0xC) = 0x20; /* PS1-layout: halfword view of f0C */
            *((u8 *)cb + 0xF) &= 0xFD; /* PS1-layout: top byte of f0C */
            func_8001DCD0(0x60C);
            effect->f2++;
        }
        break;
    case 4:
        if (Sce_flag_test(0x60C) != 0) {
            cb->f09 = 2;
            STG_SET_BYTE_PAIR(cb->f0A, cb->f0B, 0, 0);
            *(u16 *)((u8 *)cb + 0xC) = 0x800; /* PS1-layout: halfword view of f0C */
            *((u8 *)cb + 0xF) |= 2; /* PS1-layout: top byte of f0C */
            func_8001DCD0(0x60C);
            func_80053A08(0, 0xC);
            effect->f2++;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            cb->f09 = 0;
            STG_SET_BYTE_PAIR(cb->f0A, cb->f0B, 0, 0);
            func_8001DA8C(0x60A);
            effect->f2++;
        }
        break;
    case 6:
        if (Sce_flag_test(0x60C) != 0) {
            cb->f09 = 2;
            STG_SET_BYTE_PAIR(cb->f0A, cb->f0B, 0, 0);
            *(u16 *)((u8 *)cb + 0xC) = 0x20; /* PS1-layout: halfword view of f0C */
            *((u8 *)cb + 0xF) |= 2; /* PS1-layout: top byte of f0C */
            func_8001DCD0(0x60C);
            func_80053A08(0, 0xE);
            effect->f2++;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            cb->f09 = 2;
            STG_SET_BYTE_PAIR(cb->f0A, cb->f0B, 0, 0);
            *(u16 *)((u8 *)cb + 0xC) = 0x20; /* PS1-layout: halfword view of f0C */
            *((u8 *)cb + 0xF) &= 0xFD; /* PS1-layout: top byte of f0C */
            func_8001DA8C(0x61D);
            effect->f2++;
        }
        break;
    case 8:
        break;
    }
}


/* Per-frame function, switch on f02 (advanced by one per step). Acts on the D_80138040 record (bytes +9 f09, +0xA halfword
   cleared each time, +0xC halfword, +0xF flags). 0: when Sce_flag_test(0x60D) is set, f09 = 2, +0xC = 0x20, mask 0x02 of +0xF set,
   func_8001DCD0 of 0x60D and 0x619. 1: func_80053A08(0, 9), advances f02 and falls into 2 (same call). 2: once mask 0x08000000 of D_80098A58 is clear,
   f09 = 0, func_8001DA8C(0x60A). 3: when Sce_flag_test(0x60D) is set, f09 = 2, +0xC = 0x800, mask 0x02 of +0xF set,
   func_8001DCD0(0x60D), func_80053A08(0, 0xA). 4: like 2. 5: when Sce_flag_test(0x60D) is set, f09 = 2, +0xC = 0x20, mask 0x02
   of +0xF cleared, func_8001DCD0(0x60C). 6: once mask 0x08000000 of D_80098A58 is clear and Sce_flag_test(0x61D) is set, f09 = 2,
   +0xC = 0x20, mask 0x02 of +0xF set, func_8001DCD0(0x61D), func_80053A08(0, 0xF). 7: once that mask is clear, f09 = 0,
   func_8001DA8C(0x60F) (f02 stays 7). */
void func_80104FFC(StgHdlRec *h) {
    StgRec *ctl = (StgRec *)h; /* PS1-layout */
    /* NEEDED (formlint): local `step`: s8 -> s32: 1 differing line. */
    s8 step; /* NEEDED: a byte (1 listing line differs as an s32) */
    u8 *linked_record;

    step = ctl->f02;
    linked_record = PS1_P(u8, D_80138040);
    switch (step) {
    case 0:
        if (Sce_flag_test(0x60D) != 0) {
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(linked_record + 9) = 2;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xC) = 0x20;
            *(linked_record + 0xF) = *(linked_record + 0xF) | 2; /* PS1-layout */
            func_8001DCD0(0x60D);
            func_8001DCD0(0x619);
            ctl->f02 += 1;
            return;
        }
        break;
    case 1:
        func_80053A08(0, 9);
        ctl->f02 += 1;
        /* fallthrough */
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(linked_record + 9) = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            func_8001DA8C(0x60A);
            ctl->f02 += 1;
            return;
        }
        break;
    case 3:
        if (Sce_flag_test(0x60D) != 0) {
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(linked_record + 9) = 2;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xC) = 0x800;
            *(linked_record + 0xF) = *(linked_record + 0xF) | 2; /* PS1-layout */
            func_8001DCD0(0x60D);
            func_80053A08(0, 0xA);
            ctl->f02 += 1;
            return;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(linked_record + 9) = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            func_8001DA8C(0x60A);
            ctl->f02 += 1;
            return;
        }
        break;
    case 5:
        if (Sce_flag_test(0x60D) != 0) {
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(linked_record + 9) = 2;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xC) = 0x20;
            *(linked_record + 0xF) = *(linked_record + 0xF) & 0xFD; /* PS1-layout */
            func_8001DCD0(0x60C);
            ctl->f02 += 1;
            return;
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000) && (Sce_flag_test(0x61D) != 0)) {
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(linked_record + 9) = 2;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xC) = 0x20;
            *(linked_record + 0xF) = *(linked_record + 0xF) | 2; /* PS1-layout */
            func_8001DCD0(0x61D);
            func_80053A08(0, 0xF);
            ctl->f02 += 1;
            return;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(linked_record + 9) = 0;
            /* PS1-layout: record views use the explicit byte offsets below. */
            *(u16 *)(linked_record + 0xA) = 0;
            func_8001DA8C(0x60F);
        }
        break;
    }
}

/* Per-frame function: calls the handler D_8012F458[c->state] with c, then calls the function of every slot of the 8 slots at
   D_80137E18 whose flags mask 0x01 is set, then func_8001DCD0 on 0x619, 0x61A, 0x61B and 0x61C. */
void func_80105220(TitleCtl *c) {
    ObjSlot *s;

    PS1_FN(TitleFn, D_8012F458[c->state])(c);
    for (s = D_80137E18; s < D_80137E18 + 8; s++) {
        if (s->flags & 1) {
            PS1_FN(SlotFn, s->fn)(s);
        }
    }
    func_8001DCD0(0x619);
    func_8001DCD0(0x61A);
    func_8001DCD0(0x61B);
    func_8001DCD0(0x61C);
}

extern u8 D_80130184[];
extern u8 D_80130194[];

/* A step handler of the title controller (f06 is the step): 0 waits for the player's record (func_80042238), sets the callback record D_80130184 and
 * falls into 1, which puts the player at its saved position (kind 3, f09 1, f448 0x30), sets up four slots (func_8010602C 0..3), clears the flags
 * 0x606..0x609 and loads a 30-frame count into f0C; 2 waits for D_800C1B11 to be 2 and falls into 3; 3 counts f0C down and when it is below 0 sets the flag 0x606 and starts the text 0xF; 4, 6, 8 and 9 each wait
 * for mask 0x08000000 of D_80098A58 to be clear (4 loads 7 frames, 6 loads 70, 9 loads 136 and 5 and 7 count them down; 8 only sets the flags 0x606 and 0x60E and starts the text 0x12); 10 waits for
 * D_80098788 to be 0 and the count to go below 0, then releases the slots (func_80106074), hands the player back (func_80042314) and ends the controller (f00 = 0).
 * After the switch, while f06 is 1..9 (the value the step left), the callback record's per-frame code (byte 0 is 0xFF for none, word 1 the code: func_80105BF0) runs through TitleFn; from step 3 on (step 10 too) a
 * nonzero func_8001DE84() stops the Moji work, calls func_80063BA8, Cd_enqueue_2(0, 1, 0), func_8001B314 and func_80106098 and jumps to step 10 with a zero count. */
/* Set up the player, dialogue and four scene slots for the title controller.
 * Advance the callback and return the player and slots on completion or skip. */
void Stg_step_title_controller_scene(TitleCtl *controller) {
    PL_WORK *player = (PL_WORK *)D_800B51B0;

    switch (controller->f06) {
    case 0:
        if (func_80042238((u8 *)player) == 0) {
            break;
        }
        func_8001D854(0x10);
        func_8001F1DC();
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_80130194);
        controller->cb = PS1_A(D_80130184);
        controller->f06++;
        D_800AD146 = 0x64;
        /* fall through */
    case 1:
        player->kind = 3;
        player->f09 = 1;
        player->savedFix.x = 0x16160000;
        player->savedFix.y = 0xFFFF0000;
        player->savedFix.z = 0xFA800000;
        player->fBD |= 0x10;
        func_80030150(((PlSavedMotionArr *)player)->savedFix.values, ((PlSavedMotionArr *)player)->savedPos.values);
        player->savedRot.y = 0x494;
        player->savedRot.x = 0;
        player->savedRot.z = 0;
        player->f448 = 0x30;
        func_80105C18(0);
        func_80106098();
        func_8010602C(0, 0);
        func_8010602C(1, 1);
        func_8010602C(2, 2);
        func_8010602C(3, 3);
        func_8001DCD0(0x606);
        func_8001DCD0(0x607);
        func_8001DCD0(0x608);
        func_8001DCD0(0x609);
        controller->f0C = 0x1E;
        controller->f06++;
        break;
    case 2:
        if (D_800C1B11 != 2) {
            break;
        }
        controller->f06++;
        /* fall through */
    case 3:
        if (--controller->f0C < 0) {
            controller->f06++;
            func_8001DA8C(0x606);
            func_80053A08(0, 0xF);
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            controller->f0C = 7;
            controller->f06++;
            func_80053A08(0, 0x10);
            func_8001DA8C(0x606);
            func_8001DA8C(0x607);
            func_8001DA8C(0x608);
            func_8001DA8C(0x609);
        }
        break;
    case 5:
        if (--controller->f0C < 0) {
            controller->f06++;
        }
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            controller->f0C = 0x46;
            controller->f06++;
            func_8001DA8C(0x607);
            func_8001DA8C(0x608);
            func_8001DA8C(0x609);
        }
        break;
    case 7:
        if (--controller->f0C == 0) {
            controller->f06++;
            func_80053A08(0, 0x11);
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            controller->f06++;
            func_80053A08(0, 0x12);
            func_8001DA8C(0x606);
            func_8001DA8C(0x60E);
        }
        break;
    case 9:
        if (!(D_80098A58 & 0x08000000)) {
            controller->f0C = 0x88;
            controller->f06++;
        }
        break;
    case 10:
        if (D_80098788 == 0) {
            if (--controller->f0C < 0) {
                func_80106074(0);
                func_80106074(1);
                func_80106074(2);
                func_80106074(3);
                func_80042314((u8 *)player);
                controller->f00 = 0;
                D_800A395C = 1;
                func_80105D08();
                func_80105C18(1);
                func_8001DA8C(5);
                func_8001D854(0x20);
                D_800AD146 = 0x7F;
            }
        }
        break;
    }
    if (controller->f06 != 0 && controller->f06 < 10) {
        u32 *callback_record = PS1_P(u32, controller->cb);

        if (*(u8 *)callback_record != 0xFF) { /* PS1-layout: the record's first byte */
            PS1_FN(TitleFn, callback_record[1])(controller);
        }
    }
    if (controller->f06 >= 3) {
        if (func_8001DE84() != 0) {
            Moji_work_stop_all();
            func_80063BA8();
            Cd_enqueue_2(0, 1, 0);
            func_8001B314();
            controller->f06 = 10;
            controller->f0C = 0;
            func_80106098();
        }
    }
}

/* Per-frame function, switch on f02. Acts on the D_80138038[0] record s0. Steps 0-3 each wait for Sce_flag_test(0x606), then
   func_8001DCD0(0x606), set s0 f09 to 1, 0, 2, 3 in that order, clear the halfword at s0 +0xA and advance f02. 4: nothing. */
void St05_step_flag_606(StgHdlRec *h) {
    StgRec *obj = (StgRec *)h; /* PS1-layout */
    StgRec *s0 = PS1_P(StgRec, D_80138038[0]);

    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    switch ((s8)obj->f02) {
    case 0:
        if (Sce_flag_test(0x606) != 0) {
            func_8001DCD0(0x606);
            s0->f09 = 1;
            goto done;
        }
        break;
    case 1:
        if (Sce_flag_test(0x606) != 0) {
            func_8001DCD0(0x606);
            s0->f09 = 0;
            goto done;
        }
        break;
    case 2:
        if (Sce_flag_test(0x606) != 0) {
            func_8001DCD0(0x606);
            s0->f09 = 2;
            goto done;
        }
        break;
    case 3:
        if (Sce_flag_test(0x606) != 0) {
            func_8001DCD0(0x606);
            s0->f09 = 3;
        done:
            STG_SET_BYTE_PAIR(s0->state, s0->f0B, 0, 0);
            obj->f02++;
        }
        break;
    case 4:
        break;
    }
}

/* Per-frame function, switch on f2. Acts on the D_8013803C record cb. Steps 0, 1 and 2 each wait for Sce_flag_test(0x607), then
   func_8001DCD0(0x607), set cb f09 (1, 1, 2), clear cb f0A/f0B and advance f2. 3: when Sce_flag_test(0x61A) is set,
   func_80105E2C(1), func_80106074(1), func_8001DA8C(0x61D). */
void St05_step_flag_607(StgHdlRec *h) {
    StgFx *effect = (StgFx *)h; /* PS1-layout */
    TitleCtl *cb = PS1_P(TitleCtl, D_8013803C);

    /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
    switch ((s8)effect->f2) {
    /* Matching form: cases 0 and 1 keep separate identical bodies; sharing one body changes codegen (35 listing lines). */
    case 0:
        if (Sce_flag_test(0x607) != 0) {
            func_8001DCD0(0x607);
            cb->f09 = 1;
            STG_SET_BYTE_PAIR(cb->f0A, cb->f0B, 0, 0);
            effect->f2++;
        }
        break;
    case 1:
        if (Sce_flag_test(0x607) != 0) {
            func_8001DCD0(0x607);
            cb->f09 = 1;
            STG_SET_BYTE_PAIR(cb->f0A, cb->f0B, 0, 0);
            effect->f2++;
        }
        break;
    case 2:
        if (Sce_flag_test(0x607) != 0) {
            func_8001DCD0(0x607);
            cb->f09 = 2;
            STG_SET_BYTE_PAIR(cb->f0A, cb->f0B, 0, 0);
            effect->f2++;
        }
        break;
    case 3:
        if (Sce_flag_test(0x61A) != 0) {
            func_80105E2C(1);
            func_80106074(1);
            func_8001DA8C(0x61D);
        }
        break;
    }
}

/* Per-frame function, switch on step (timer counts down). Acts on the D_80138040 record sub (f09 set, halfword at +0xA cleared
   at each change). 0, 1: when Sce_flag_test(0x608) is set, func_8001DCD0(0x608), f09 = 1. 2: same wait, func_8001DCD0(0x608),
   timer 0x3C. 3: at 0 f09 = 2, timer 0xF0. 4: at 0 f09 = 3; otherwise Sce_flag_test(0x60E) skips ahead. 5: when
   Sce_flag_test(0x61B) is set, f09 = 0. 6: nothing. */
void St05_step_flag_608(StgHdlRec *h) {
    StgStepRec *step_record = (StgStepRec *)h; /* PS1-layout */
    StgRec *sub = PS1_P(StgRec, D_80138040);
    u32 t; /* wide copy of the timer: the plain u16 compare compiles to andi instead of sll (matching form) */

    switch (step_record->step) {
    case 0: /* identical to case 1: the original has two separate arms (matching form) */
        if (Sce_flag_test(0x608) != 0) {
            func_8001DCD0(0x608);
            sub->f09 = 1;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        }
        break;
    case 1:
        if (Sce_flag_test(0x608) != 0) {
            func_8001DCD0(0x608);
            sub->f09 = 1;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        }
        break;
    case 2:
        if (Sce_flag_test(0x608) != 0) {
            func_8001DCD0(0x608);
            step_record->timer = 0x3C;
            step_record->step = step_record->step + 1;
        }
        break;
    case 3:
        t = step_record->timer - 1;
        step_record->timer = t;
        if ((t << 16) == 0) {
            sub->f09 = 2;
            ((StgHalfA *)sub)->fA = 0;
            step_record->timer = 0xF0;
            step_record->step = step_record->step + 1;
        }
        break;
    case 4:
        t = step_record->timer - 1;
        step_record->timer = t;
        if ((t << 16) == 0) {
            sub->f09 = 3;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        } else if (Sce_flag_test(0x60E) != 0) {
            step_record->step = step_record->step + 1;
        }
        break;
    case 5:
        if (Sce_flag_test(0x61B) != 0) {
            sub->f09 = 0;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        }
        break;
    case 6: /* empty arm that gives the jump table its seventh entry */
        break;
    }
}

/* Per-frame function, switch on step (timer counts down). Acts on the D_80138044 record sub. 0, 1: when Sce_flag_test(0x609) is
   set, func_8001DCD0(0x609), sub f09 = 1. 2: same wait, func_8001DCD0(0x609), timer 0x1E. 3: at 0 sub f09 = 2 and the step advances;
   every call falls into 4. 4: when Sce_flag_test(0x61C) is set, func_80105E2C(3), func_80106074(3), func_8001DA8C(0x61E). */
void St05_step_flag_609(StgHdlRec *h) {
    StgStepRec *step_record = (StgStepRec *)h; /* PS1-layout */
    StgRec *sub = PS1_P(StgRec, D_80138044);
    u32 t; /* the timer test as (t << 16) == 0 on a wide copy: the plain u16 compare compiles to andi instead of sll (matching form) */

    switch (step_record->step) {
    case 0: /* identical to case 1: the original has two separate arms (matching form) */
        if (Sce_flag_test(0x609) != 0) {
            func_8001DCD0(0x609);
            sub->f09 = 1;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        }
        break;
    case 1:
        if (Sce_flag_test(0x609) != 0) {
            func_8001DCD0(0x609);
            sub->f09 = 1;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        }
        break;
    case 2:
        if (Sce_flag_test(0x609) != 0) {
            func_8001DCD0(0x609);
            step_record->timer = 0x1E;
            step_record->step = step_record->step + 1;
        }
        break;
    case 3:
        t = step_record->timer - 1;
        step_record->timer = t;
        if ((t << 16) == 0) {
            sub->f09 = 2;
            ((StgHalfA *)sub)->fA = 0;
            step_record->step = step_record->step + 1;
        }
        /* fallthrough */
    case 4:
        if (Sce_flag_test(0x61C) != 0) {
            func_80105E2C(3);
            func_80106074(3);
            func_8001DA8C(0x61E);
        }
        break;
    }
}

/* Calls func_8001EC0C and func_8001F070; the argument is unused. */
void func_80105BF0(TitleCtl *ctl) {
    func_8001EC0C();
    func_8001F070();
}

extern StgEnt8 D_80130668[];
extern u32 D_8012F454;
extern u32 D_800C4C6C[];
/* Loads the entry list_index (low byte, as s8) of the table D_80130668: entry f0 is a count and entry f4 the address of that many 20-byte
   records. Clears D_8012F454, then for each record: idx = its first byte, func_8001EAE8 on the record, D_80138038[idx] =
   D_800C4C6C[idx], mask 0x20 of byte 6 of that object cleared, and mask 0x80000000 >> idx of D_8012F454 set. */
void func_80105C18(s32 list_index) {
    /* NEEDED (formlint): cast `(s8)` removed (expression): 9 differing lines, size 240 -> 236 B. */
    StgEnt8 *e = &D_80130668[(s8)list_index];
    /* NEEDED (formlint): local `i`: s16 -> s32: 41 differing lines, size 240 -> 224 B. */
    s16 i; /* asm: `sll v0,s1,16; sra v0,v0,16` narrows the counter (s1/v0) that an addiu steps */
    s32 idx;
    u32 rec;
    D_8012F454 = 0;
    i = 0;
    if (e->f0 != 0) {
        do {
            u8 *p = PS1_P(u8, i * 20 + e->f4);
            idx = *p;
            func_8001EAE8(p);
            i++;
            rec = D_80138038[idx] = D_800C4C6C[idx];
            PS1_P(u8, rec)[6] &= 0xDF;
            D_8012F454 |= (1u << 31) >> idx;
        } while ((u32)i < e->f0);
    }
}

/* Runs while D_8012F454 has bits set. For each set mask (0x80000000 >> slot) it takes the object D_80138038[slot] and kind =
   func_8002FE74(obj f01). Kind 0x20: obj f08 = 2, then calls the function found as table(scratchpad +0x58)[f02][f04](obj).
   Kind 0x60: obj f08 = 2, then calls table(scratchpad +0x60)[f02](obj). The mask is cleared afterwards, whatever the kind. */
void func_80105D08(void) {
    s32 slot;
    StgRec *obj;
    s32 kind;

    for (slot = 0; D_8012F454 != 0; slot++) {
        if (D_8012F454 & ((1u << 31) >> slot)) {
            obj = PS1_P(StgRec, D_80138038[slot]);
            kind = func_8002FE74(obj->f01);
            switch (kind) {
            case 0x20: {
                obj->f08 = 2;
                PS1_FN(ObjCall, (PS1_P(u32, (PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58))))[obj->f02]))[obj->f04])((ObjHdr *)obj);
                break;
            }
            case 0x60: {
                obj->f08 = 2;
                PS1_FN(ObjCall, (PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60))))[obj->f02])((ObjHdr *)obj);
                break;
            }
            }
            D_8012F454 &= ~((1u << 31) >> slot);
        }
    }
}

/* The same routine as func_80105F2C below, byte for byte (the stage scripts of text_801060D4.c call this copy for slots 0 and 3..8, this file for 1
 * and 3): runs the queued call of one slot (0..31) if its bit is set in D_8012F454. */
void func_80105E2C(s8 slot) {
    StgRec *obj;
    s32 kind;

    if (D_8012F454 & ((1u << 31) >> slot)) {
        obj = PS1_P(StgRec, D_80138038[slot]);
        kind = func_8002FE74(obj->f01);
        switch (kind) {
        case 0x20: {
            obj->f08 = 2;
            /* codegen: obj->f02 is read in each arm; one local read before the switch gives 17 differing lines, 256 -> 260 B */
            PS1_FN(ObjCall, (PS1_P(u32, (PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58))))[obj->f02]))[obj->f04])((ObjHdr *)obj);
            break;
        }
        case 0x60: {
            obj->f08 = 2;
            PS1_FN(ObjCall, (PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60))))[obj->f02])((ObjHdr *)obj);
            break;
        }
        }
        D_8012F454 &= ~((1u << 31) >> slot);
    }
}

/* Runs the queued call of one slot (slot, 0..31): the same step as one pass of func_80105D08's loop, only if the slot's bit is set in D_8012F454. */
void func_80105F2C(s8 slot) {
    StgRec *obj;
    s32 kind;

    if (D_8012F454 & ((1u << 31) >> slot)) {
        obj = PS1_P(StgRec, D_80138038[slot]);
        kind = func_8002FE74(obj->f01);
        switch (kind) {
        case 0x20: {
            obj->f08 = 2;
            PS1_FN(ObjCall, (PS1_P(u32, (PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58))))[obj->f02]))[obj->f04])((ObjHdr *)obj);
            break;
        }
        case 0x60: {
            obj->f08 = 2;
            PS1_FN(ObjCall, (PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60))))[obj->f02])((ObjHdr *)obj);
            break;
        }
        }
        D_8012F454 &= ~((1u << 31) >> slot);
    }
}

extern u32 D_80130638[];

/* Slot slot_index (low byte) of the 8-entry array D_80137E18: flags = 1, pad bytes 1 and 2 cleared (pad byte 0 kept), fn = D_80130638[handler_index
   (low byte)]. */
void func_8010602C(s32 slot_index, s32 handler_index) {
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 4 differing lines, size 72 -> 68 B. */
    ObjSlot *slot = &D_80137E18[slot_index & 0xFF];

    slot->flags = 1;
    slot->pad1[1] = 0;
    slot->pad1[2] = 0;
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 3 differing lines, size 72 -> 68 B. */
    slot->fn = D_80130638[handler_index & 0xFF];
}

/* Clears the flags of slot slot_index (low byte) of D_80137E18. */
void func_80106074(s32 slot_index) {
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 3 differing lines, size 36 -> 32 B. */
    D_80137E18[slot_index & 0xFF].flags = 0;
}

/* Clears the flags of all 8 slots of D_80137E18, stores the slot index in each one's first pad byte and clears its next two
   bytes; then clears the byte after the eighth slot. */
void func_80106098(void) {
    ObjSlot *s;
    s32 i;

    i = 0;
    s = D_80137E18;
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
