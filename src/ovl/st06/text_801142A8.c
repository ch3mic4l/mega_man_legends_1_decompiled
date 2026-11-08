#include "common.h"
#include "nearobj.h"
#include "movecheck.h"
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
#include "actorhelpers.h"
#include "ovl/st06_decls.h"
/* Switch on the byte f09, then func_8002FEA4(record, f44, 0, 0) in every case. 0: f09 += 1 when
 * D_80098A72 == 0. 1: when mask 0x08000000 of D_80098A58 is clear: f44 = 0x200, f0C = -0x60, f09
 * += 1. 2: counts the byte f0C down; when it reaches 0: f0C = 3, f44 = 0, f09 += 1. 3: when
 * D_800C4C51 == 2: pos = (0x1EA, -1, -0x130D), f44 = 0x140, f0C = -0x22, f56 = 0, f1C, f20 and f24
 * = pos x, y and z << 16, f09 += 1. 4: counts f0C down; when it reaches 0: f08 = 2, f09 = 0. */
void func_801142A8(StgRec *r, s32 spare) {
    u32 t; /* the timer minus one, tested as a byte: the plain (u8)r->f0C == 0 compiles to an andi instead of the original's sll 24 */

    switch (r->f09) {
    case 0:
        if (D_80098A72 == 0) {
            r->f09 = r->f09 + 1;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            r->f44 = 0x200;
            r->f0C = -0x60;
            r->f09 = r->f09 + 1;
        }
        break;
    case 2:
        t = *(u8 *)&r->f0C - 1;
        r->f0C = t;
        if ((t << 0x18) == 0) {
            r->f0C = 3;
            r->f44 = 0;
            r->f09 = r->f09 + 1;
        }
        break;
    case 3:
        if (D_800C4C51 == 2) {
            u8 next = r->f09 + 1; /* read before the stores, as the original does (a u32 local changes 51 lines and shrinks the function from 392 to 368 bytes) */

            r->pos.x = 0x1EA;
            r->pos.y = -1;
            r->pos.z = -0x130D;
            r->f44 = 0x140;
            r->f0C = -0x22;
            r->f56 = 0;
            r->f1C = (u32)r->pos.x << 0x10;
            r->f20 = (u32)r->pos.y << 0x10;
            r->f24 = (u32)r->pos.z << 0x10;
            r->f09 = next;
        }
        break;
    case 4:
        t = *(u8 *)&r->f0C - 1;
        r->f0C = t;
        if ((t << 0x18) == 0) {
            r->f08 = 2;
            r->f09 = 0;
        }
        break;
    }
    func_8002FEA4((u8 *)r, r->f44, 0, 0);
}

/* Calls func_80031824(r); spare is unused. */
void func_80114430(StgRec *r, s32 spare) {
    func_80031824((u8 *)r);
}

/* Calls the handler D_8012547C[f3](record); f3 is the index byte of the StgFx header. */
void func_80114450(ObjHdr *h) {
    StgFx *fx_rec = (StgFx *)h;
    PS1_FN(StgFxFn, D_8012547C[fx_rec->f3])(fx_rec);
}

/* Calls the handler D_80125480[f08](record), then func_80114880(record). */
void func_8011448C(StgFx *h) {
    StgRec *stg_rec = (StgRec *)h;
    PS1_FN(StgFn, D_80125480[stg_rec->f08])(stg_rec);
    func_80114880(stg_rec);
}

/* Handler with two phases on f09.
 * f09 == 0: ORs 2 into f00, calls func_8002F9C4(r, 0), sets f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210, f78 = 0,
 * adds func_80048E6C(r) to pos.y (stored at +0x16, and shifted left 16 into f20), calls func_800322A8(r, t[0], t[1]) with
 * t = D_801254A4 + f08 * 4, sets f0D = 0, f0E = 1, f0F = 0 and f09 += 1.
 * Otherwise: copies the 8 bytes at +0x14 to +0x2C, the 16 bytes at f1C to +0x34 and the 8 bytes at +0x54 to +0x5C, calls
 * func_80032488(r); when D_800C4C51 == 1 sets f09 = 0 and f08 += 1.
 * Always ends with func_8002C8CC(r, 0x30, 0x200, 0). */
#ifdef NON_MATCHING
void func_801144DC(StgRec *r) {
    u16 new_y;
    u8 *row;

    if (r->f09 == 0) {
        r->f00 |= 2;
        func_8002F9C4((u8 *)r, 0);
        r->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
        r->f15E = 0x4210;
        r->f78 = 0;
        new_y = (u16)r->pos.y + func_80048E6C((u8 *)r);
        *(u16 *)((u8 *)r + 0x16) = new_y; /* PS1-layout */
        r->f20 = (s32)((u32)new_y << 0x10);
        row = &D_801254A4[r->f08 * 4];
        func_800322A8((u8 *)r, row[0], row[1]);
        r->f0D = 0;
        r->f0E = 1;
        r->f0F = 0;
        r->f09 = (u8)(r->f09 + 1);
    } else {
        *(Bytes8 *)((u8 *)r + 0x2C) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
        *(Quad4 *)((u8 *)r + 0x34) = *(Quad4 *)&r->f1C; /* PS1-layout */
        *(Bytes8 *)((u8 *)r + 0x5C) = *(Bytes8 *)((u8 *)r + 0x54); /* PS1-layout */
        func_80032488((u8 *)r);
        if (D_800C4C51 == 1) {
            r->f09 = 0;
            r->f08 = (u8)(r->f08 + 1);
        }
    }
    func_8002C8CC((u8 *)r, 0x30, 0x200, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_801144DC);
#endif

/* Handler with two phases on f09.
 * f09 == 0: calls func_800322A8(r, t[0], t[1]) with t = D_801254A4 + f08 * 4, sets f0C = t[2] and f09 += 1.
 * Otherwise: copies the 8 bytes at +0x14 to +0x2C, the 16 bytes at f1C to +0x34 and the 8 bytes at +0x54 to +0x5C; when f08 == 2 and
 * fA4 == 0x17 sets f10C = 0xC; when fA7 == -1 it counts f0C down and, once f0C is 0, sets f09 = 0 and f08 += 1; then calls func_80032488(r).
 * Always ends with func_8002C8CC(r, 0x30, 0x200, 0). */
void func_80114648(StgRec *r) {
    u8 *temp_s0;
    u8 temp_v0;

    if (r->f09 == 0) {
        temp_s0 = &D_801254A4[r->f08 * 4];
        func_800322A8((u8 *)r, temp_s0[0], temp_s0[1]);
        r->f0C = temp_s0[2];
        r->f09 = (u8)(r->f09 + 1);
    } else {
        *(Bytes8 *)((u8 *)r + 0x2C) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
        *(Quad4 *)((u8 *)r + 0x34) = *(Quad4 *)&r->f1C; /* PS1-layout */
        *(Bytes8 *)((u8 *)r + 0x5C) = *(Bytes8 *)((u8 *)r + 0x54); /* PS1-layout */
        if (r->f08 == 2 && r->fA4 == 0x17) {
            r->f10C = 0xC;
        }
        if (r->fA7 == -1) {
            temp_v0 = r->f0C;
            if (temp_v0 == 0) {
                r->f09 = 0;
                r->f08 = (u8)(r->f08 + 1);
            } else {
                r->f0C = (u8)(temp_v0 - 1);
            }
        }
        func_80032488((u8 *)r);
    }
    func_8002C8CC((u8 *)r, 0x30, 0x200, 0);
}

/* Handler with two phases on f09.
 * f09 == 0: calls func_800322A8(r, t[0], t[1]) with t = D_801254A4 + f08 * 4 and sets f09 += 1.
 * Otherwise: copies the 8 bytes at +0x14 to +0x2C, the 16 bytes at +0x1C to +0x34 and the 8 bytes at +0x54 to +0x5C, then calls func_80032488(r).
 * Always ends with func_8002C8CC(r, 0x30, 0x200, 0). */
void func_80114798(StgRec *r) {
    u8 *temp_v0;

    if (r->f09 == 0) {
        temp_v0 = &D_801254A4[r->f08 * 4];
        func_800322A8((u8 *)r, temp_v0[0], temp_v0[1]);
        r->f09 = (u8)(r->f09 + 1);
    } else {
        *(Bytes8 *)((u8 *)r + 0x2C) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
        *(Quad4 *)((u8 *)r + 0x34) = *(Quad4 *)((u8 *)r + 0x1C); /* PS1-layout */
        *(Bytes8 *)((u8 *)r + 0x5C) = *(Bytes8 *)((u8 *)r + 0x54); /* PS1-layout */
        func_80032488((u8 *)r);
    }
    func_8002C8CC((u8 *)r, 0x30, 0x200, 0);
}

typedef struct StgTrig {
    u8 f0;  /* 0x0: D_800C4C51 value to match, 0xFF ends the table */
    u8 f1;
    s16 f2; /* 0x2: D_800C4C58 value to match */
} StgTrig;
PS1_LAYOUT(StgTrig, 4);

extern StgTrig D_801254C8[];

/* Reads the entry D_801254C8[f0D]. When its first byte is not 0xFF, D_800C4C51 equals it and D_800C4C58 equals the entry's f2, it does
 * f0D += 1, f0F = 0 and flips f0E (f0E = f0E == 0). Then, when f0E is nonzero, it sets fFC to 1 if fFC was 0xB and to 0xB otherwise
 * (only while f0F == 0) and steps f0F = (f0F + 1) & 3; when f0E is zero it sets fFC = 0xB and f0F = 0. */
void func_80114880(StgRec *r) {
    StgTrig *e = &D_801254C8[r->f0D];
    u32 stage = e->f0;

    if (stage != 0xFF && D_800C4C51 == stage && D_800C4C58 == e->f2) {
        r->f0D++;
        r->f0F = 0;
        r->f0E = (s8)r->f0E == 0;
    }
    /* f0E is read again here, not cached: a local copy changes 19 lines (204 -> 196 B) */
    if ((s8)r->f0E != 0) {
        if ((s8)r->f0F == 0) {
            u8 next = 0xB; /* u8 local kept: widening it to u32/s32 changes 6 lines */

            if (r->fFC == 0xB) {
                next = 1;
            }
            r->fFC = next;
        }
        r->f0F = (r->f0F + 1) & 3;
        return;
    }
    r->fFC = 0xB;
    r->f0F = 0;
}

/* Runs the state handler of a stage record: calls the function that the table D_8012551C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8011494C(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8012551C[obj->f08])(obj);
}

extern u8 D_800B5558[];

/* Initialisation: sets bits 1 and 2 (mask 0x6) of f00, calls func_8002F9C4(rec, 0), sets f158 = 0x02000200, the word at +0x15C = 0x42100200 and zeroes
 * f78, f10 and f58. It adds func_80031BEC(pos, D_800B5558, f56, 0x200) to f56 and func_80031CA4(pos, D_800B5558, 0xC00, 0x400) to f54 (both masked
 * with 0xFFF first), copies pos to f2C8.pos, zeroes f2C8.f08/f0C/f10/f14 and f0B, adds 1 to f08 and calls func_80032304(rec, 0, 0) and func_800334C4(rec).
 * Finally the vector (0, 0, -0x1000) goes through ApplyMatrix with the matrix at f160 and VectorNormalS stores the result at +0x44. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with unused locals that shape the frame (D5) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80114988(StgRec *rec) {
    SVECTOR dir;
    s32 pad[4]; /* unused frame space: the original's VECTOR sits 0x10 bytes above the SVECTOR */
    VECTOR dir_world;
    SVECTOR *pos_ptr;

    rec->f00 |= 6;
    func_8002F9C4((u8 *)rec, NULL);
    pos_ptr = (SVECTOR *)&rec->pos;
    rec->f78 = 0;
    rec->f10 = 0;
    rec->f158 = 0x02000200;
    *(u32 *)((u8 *)rec + 0x15C) = 0x42100200; /* PS1-layout: the word over f15C/f15E */
    rec->f78 = 0;
    rec->f10 = 0;
    rec->f58 = 0;
    rec->f56 = rec->f56 & 0xFFF;
    rec->f54 = rec->f54 & 0xFFF;
    rec->f56 = rec->f56 + func_80031BEC(pos_ptr, (SVECTOR *)D_800B5558, rec->f56, 0x200);
    rec->f54 = rec->f54 + func_80031CA4(pos_ptr, (SVECTOR *)D_800B5558, 0xC00, 0x400);
    rec->f2C8.pos = rec->pos;
    rec->f2C8.f10 = 0; /* stores kept in the original's order: 0x2D8, 0x2DC, then 0x2D0, 0x2D4 */
    rec->f2C8.f14 = 0;
    rec->f2C8.f08 = 0;
    rec->f2C8.f0C = 0;
    rec->f0B = 0;
    rec->f08 = rec->f08 + 1;
    func_80032304((u8 *)rec, 0, 0);
    func_800334C4((u8 *)rec);
    dir.vx = 0;
    dir.vy = 0;
    dir.vz = -0x1000;
    ApplyMatrix(&rec->f160, &dir, &dir_world);
    VectorNormalS(&dir_world, (SVECTOR *)((u8 *)rec + 0x44)); /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80114988);
#endif

/* f08 += 1. */
void func_80114AE8(StgRec *r) {
    r->f08++;
}

/* f08 += 1, then func_8001A050(0xFF, &pos). */
void func_80114AFC(StgRec *r) {
    r->f08++;
    func_8001A050(0xFF, &r->pos);
}

/* Copies pos to pos2, calls func_80114FA8(r, f0B), increments f0B, then sets pos = f2C8.pos + ((f44, f46, f48) * (f0B * 0x64) >> 12),
 * calls func_80032538(r) and func_800334C4(r).
 * When func_80114F10(r) is nonzero: func_8001B2F0(0x12), func_8001A050(0x140, &pos), pos2 = pos, f08 += 2, func_80032304(r, 2, 0),
 * func_800334C4(r), f0B *= 2 and returns.
 * Otherwise, when f0B >= 0x14: func_8001B2F0(0x12), f08 += 1, func_80032304(r, 1, 0), func_800334C4(r), state = 0xF.
 * Ends with func_80114F48(r) and f2C8.f14 = f0B * 2 (not reached on the first path). */
void func_80114B30(StgRec *r) {
    s32 temp_v0;
    u8 temp_a1;

    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    func_80114FA8(r, (s32) r->f0B);
    temp_a1 = r->f0B + 1;
    temp_v0 = (temp_a1 & 0xFF) * 0x64;
    r->f0B = temp_a1;
    r->pos.x = (u16) r->f2C8.pos.x + ((s32) (r->f44 * temp_v0) >> 0xC);
    r->pos.y = (u16) r->f2C8.pos.y + ((s32) (r->f46 * temp_v0) >> 0xC);
    r->pos.z = (u16) r->f2C8.pos.z + ((s32) (r->f48 * temp_v0) >> 0xC);
    func_80032538(r);
    func_800334C4((u8 *)r);
    if (func_80114F10(r) != 0) {
        func_8001B2F0(0x12);
        func_8001A050(0x140, &r->pos);
        ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
        r->f08 += 2;
        func_80032304((u8 *)r, 2, 0);
        func_800334C4((u8 *)r);
        r->f0B *= 2;
        return;
    }
    if ((u8) r->f0B >= 0x14U) {
        func_8001B2F0(0x12);
        r->f08 += 1;
        func_80032304((u8 *)r, 1, 0);
        func_800334C4((u8 *)r);
        r->state = 0xF;
    }
    func_80114F48(r);
    r->f2C8.f14 = r->f0B * 2;
}

/* When fA7 is negative it decrements state; at 0 it calls func_8001A050(0x140, &pos), copies pos to pos2, f08 += 1, func_80032304(r, 2, 0),
 * func_800334C4(r), f0B *= 2 and returns. Otherwise (or while state is nonzero) it calls func_80032538(r), func_800334C4(r), func_80114F48(r). */
void func_80114CFC(StgRec *r) {
    StgMove *m;

    m = (StgMove *)r;
    if (r->fA7 < 0) {
        r->state = (u8)(r->state - 1);
        if (r->state == 0) {
            func_8001A050(0x140, &r->pos);
            *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos; /* PS1-layout */
            r->f08 = (u8)(r->f08 + 1);
            func_80032304((u8 *)r, 2, 0);
            func_800334C4((u8 *)r);
            r->f0B = (u8)(r->f0B * 2);
            return;
        }
    }
    func_80032538(r);
    func_800334C4((u8 *)r);
    func_80114F48(r);
}

/* Returns along the saved position as the byte countdown expires, clearing its occupancy bit.
 * Saves the countdown before animation and pose updates. The actor identity is unknown. */
void func_80114DC4(StgRec *rec) {
    StgSaved06 *saved = &rec->f2C8;
    s32 distance;
    u8 frames_left; /* NEEDED: u32/s32 gives 7 lines off, 280 vs 288 B. */

    if (rec->fA7 < 0) {
        *(Bytes8 *)&((StgMove *)rec)->pos2 = *(Bytes8 *)&((StgMove *)rec)->pos; /* PS1-layout */
        func_8011505C(rec, rec->f0B >> 1);
        frames_left = rec->f0B - 1;
        distance = frames_left * 0x32;
        rec->f0B = frames_left;
        rec->pos.x = saved->pos.x + ((rec->f44 * distance) >> 0xC);
        rec->pos.y = saved->pos.y + ((rec->f46 * distance) >> 0xC);
        rec->pos.z = saved->pos.z + ((rec->f48 * distance) >> 0xC);
        if (rec->f0B == 0) {
            rec->f08 += 1;
        }
    }
    saved->f14 = rec->f0B;
    func_80032538(rec);
    func_800334C4((u8 *)rec);
}

/* f0C = 1, func_80031824(record), func_8001B2F0(0x12). */
void func_80114EE4(StgRec *h) {
    u8 *rec_bytes = (u8 *)h;
    h->f0C = 1;
    func_80031824(rec_bytes);
    func_8001B2F0(0x12);
}

/* Returns 1 when the top byte of f2C8.f08 is nonzero; otherwise returns func_80049C24(r) != 0. */
s32 func_80114F10(StgRec *r) {
    if ((r->f2C8.f08 & (0xFFu << 24)) == 0) {
        return func_80049C24((u8 *)r) != 0;
    }
    return 1;
}

/* Two effect words at record +0x2D0, passed together to func_800341BC. */
typedef struct {
    u32 words[2];
} Stg06EffectWords;
PS1_LAYOUT(Stg06EffectWords, 8);

/* Starts an effect from joint 4 using the two words at +0x2D0, then clears the first word.
 * The effect's identity is unknown. */
void func_80114F48(StgRec *owner) {
    func_800341BC((u8 *)&owner->f180[4], 0x20, 0, 0xA000, owner->f01,
                 (u8 *)((Stg06EffectWords *)((u8 *)owner + 0x2D0))->words /* PS1-layout */, 0x64000010, 0, 0);
    owner->f2C8.f08 = 0;
}

/* When func_80031518() returns a record c: c f00 = 1, f02 = 0x16, f03 = (u8)arg1, fB8 = this
 * record's address, copies 8 bytes from this record's pos (+0x14) to c + 0xAC and 8 bytes at +0x54
 * from this record to c, sets fB4 = 0x808080, and sets the mask (1 << arg1) in the word f10 of
 * this record's f2C8 record. */
void func_80114FA8(StgRec *r, s32 arg1) {
    StgRec *c = (StgRec *)func_80031518();

    if (c != 0) {
        c->f00 = 1;
        c->f02 = 0x16;
        c->f03 = (u8)arg1;
        c->fB8 = PS1_A(r);
        *(Bytes8 *)((u8 *)c + 0xAC) = *(Bytes8 *)&r->pos; /* PS1-layout */
        *(Bytes8 *)&((StgMove *)c)->rot = *(Bytes8 *)&((StgMove *)r)->rot; /* PS1-layout */
        c->fB4 = 0x808080;
        r->f2C8.f10 |= 1 << arg1;
    }
}

/* Clears the mask (1 << bit_idx) in f2C8.f10. */
void func_8011505C(StgRec *r, s32 bit_idx) {
    r->f2C8.f10 &= ~(1 << bit_idx);
}

extern u32 D_80125538[];

/* An outer handler (ObjCall): the record is viewed in place; a StgRec * local copied from the parameter schedules the a0 save differently (5 differing lines). */
/* An ObjCall handler: when bit 1 of f00 is set it calls func_8002C8CC(obj, 0x30, 0x100, 0), then runs the state handler D_80125538[f08] and
 * adds 1 to f0E. Once f0E reaches 3 it clears f0E and adds 1 to fFC, which is set back to 1 when it reaches 5. */
void func_80115078(ObjHdr *obj) {
    if (((StgRec *)obj)->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x30, 0x100, 0);
    }
    PS1_FN(StgFn, D_80125538[((StgRec *)obj)->f08])((StgRec *)obj);
    ((StgRec *)obj)->f0E++;
    if ((s8)((StgRec *)obj)->f0E >= 3) {
        ((StgRec *)obj)->f0E = 0;
        ((StgRec *)obj)->fFC++;
        if (((StgRec *)obj)->fFC >= 5) {
            ((StgRec *)obj)->fFC = 1;
        }
    }
}

/* ORs 6 into f00, calls func_8002F9C4(r, 0), sets f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210, f78, f10, f44, f46, f48, f4C,
 * f4E and f50 to 0, calls func_800322A8(r, 0x10, 0). When the byte f0C is not 0xFF f08 += 1; otherwise f08 = 6 (the word at +0x8 is cleared first).
 * Finally clears the word at +0xC (f0C..f0F). */
#ifdef NON_MATCHING
void func_80115128(StgRec *r) {
    u8 v;

    r->f00 |= 6;
    func_8002F9C4((u8 *)r, 0);
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    r->f15E = 0x4210;
    r->f78 = 0;
    r->f10 = 0;
    r->f44 = 0;
    r->f46 = 0;
    r->f48 = 0;
    r->f4C = 0;
    r->f4E = 0;
    r->f50 = 0;
    func_800322A8((u8 *)r, 0x10, 0);
    if (*(u8 *)&r->f0C != 0xFF) {
        v = r->f08 + 1;
    } else {
        v = 6;
        *(u32 *)((u8 *)r + 0x8) = 0; /* PS1-layout: a word over f08..f0B */
    }
    r->f08 = v;
    *(u32 *)((u8 *)r + 0xC) = 0; /* PS1-layout: a word over f0C..f0F */
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80115128);
#endif

/* Calls func_80032488(r) and func_8002FEA4(r, 0x61, 0, 0), increments f0F and does f08 += 1 when f0F was 0x2D. */
void func_801151D8(StgRec *r) {
    u8 temp_v0;

    func_80032488(r);
    func_8002FEA4((u8 *)r, 0x61, 0, 0);
    temp_v0 = r->f0F;
    r->f0F = (u8) (temp_v0 + 1);
    if ((s8) temp_v0 == 0x2D) {
        r->f08 = (u8) (r->f08 + 1);
    }
}

/* Calls func_80032488(r). */
void func_80115248(StgRec *r) {
    func_80032488(r);
}

/* Adds -0x400000 to f20, calls func_80030150 with the three words from +0x1C and pos, then func_80032488(r). */
void func_80115268(StgRec *r) {
    r->f20 += 0xFFC00000;
    func_80030150(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values); /* PS1-layout: three words from 0x1C */
    func_80032488(r);
}

/* Takes the record at D_800C4C6C[0]: copies its pos, fix.x and fix.z, sets fix.y = its fix.y + 0x02600000, calls
 * func_80030150(&fix, &pos), then func_80032488(r). */
void func_801152B0(StgRec *r) {
    StgMove *m = (StgMove *)r;
    StgMove *src = PS1_P(StgMove, D_800C4C6C[0]);

    m->pos = src->pos;
    m->fix.x = src->fix.x;
    m->fix.y = src->fix.y + 0x02600000;
    m->fix.z = src->fix.z;
    func_80030150(((StgMotionArr *)m)->fix.values, ((StgMotionArr *)m)->pos.values);
    func_80032488((u8 *)r);
}

/* Sets a stage object to the position words f1C and f24 of the record D_800C4C6C[0] points at, toggles its flag f0F (bit 0)
 * and moves f1C by -0x80000 when the bit is now set, +0x80000 when clear (so the object alternates on either side of that
 * position, 8 units in the 16.16 position word), then calls func_80030150 with the words at +0x1C and the halfwords at +0x14
 * and finishes with func_80032488(obj). Argument: obj, the stage object record. No return value. What the record at
 * D_800C4C6C[0] is and what the two callees do is not read here, so the name stays func_. */
void func_80115330(StgRec *obj) {
    StgRec *src = PS1_P(StgRec, D_800C4C6C[0]);

    obj->f1C = src->f1C;
    obj->f24 = src->f24;
    obj->f0F = obj->f0F ^ 1; /* f0F is read again by the test below: caching it in a local is 16 differing lines, size 128 -> 132 B (formlint) */
    if (obj->f0F & 1) {
        obj->f1C = obj->f1C + 0xFFF80000;
    } else {
        obj->f1C = obj->f1C + 0x80000;
    }
    func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values); /* PS1-layout */
    func_80032488((u8 *)obj);
}

/* State machine on f09. f09 == 0: sets f09 = 1, state = 0x1E, f0B = 3, f46 = -0x40, f44 = 0, f4E = 2 and continues as for f09 == 1.
 * f09 == 1: calls func_8002FEA4(r, f44 * 0x10, f46 * 0x10, 0), f46 += f4E; when func_8004B414(r) & 0x1000 is set it calls
 * func_8001A050(0x155, &pos), decrements f0B, sets f46 = -0x40, doubles f4E and does f09 += 1 once f0B reaches 0. Then it toggles state:
 * at 0 it calls func_8001DA8C(0x640) and func_8001DA8C(0x51) and increments it, otherwise it decrements it. Ends with func_80032488(r).
 * Any other f09 only calls func_80032488(r). */
void func_801153B0(StgRec *r) {
    u8 step; /* narrow: widening it to u32/s32 changes 8 lines and shrinks the function from 308 to 300 bytes */
    u8 cnt; /* narrow: widening it to u32/s32 changes 6 lines and shrinks the function from 308 to 304 bytes */
    s32 idx;

    step = r->f09;
    idx = step;
    if (idx != 1) {
        /* two separate tests with the same exit, kept apart: a switch or one merged test orders the compares differently */
        if (idx >= 2) {
            func_80032488((u8 *)r);
            return;
        }
        if (idx != 0) {
            func_80032488((u8 *)r);
            return;
        }
        r->f09 = step + 1;
        r->state = 0x1E;
        r->f0B = 3;
        r->f46 = -0x40;
        r->f44 = 0;
        r->f4E = 2;
    }
    func_8002FEA4((u8 *)r, (s16)((u16)r->f44 * 0x10), (s16)((u16)r->f46 * 0x10), 0);
    r->f46 = r->f46 + r->f4E;
    if (func_8004B414((u8 *)r) & 0x1000) {
        func_8001A050(0x155, &r->pos);
        cnt = r->f0B - 1;
        r->f46 = -0x40;
        r->f4E = (u16)r->f4E * 2;
        r->f0B = cnt;
        if (cnt == 0) {
            r->f09 = r->f09 + 1;
        }
    }
    if (r->state == 0) {
        func_8001DA8C(0x640);
        func_8001DA8C(0x51);
        r->state = r->state + 1;
    } else {
        r->state = r->state - 1;
    }
    func_80032488((u8 *)r);
}

/* Sets f15E = 0x4210, then calls the handler D_80125554[f08](record). */
void func_801154E4(ObjHdr *h) {
    StgRec *stg_rec = (StgRec *)h;
    stg_rec->f15E = 0x4210;
    PS1_FN(StgFn, D_80125554[stg_rec->f08])(stg_rec);
}

/* ORs 2 into f00, calls func_8002F9C4(r, 0), sets f56 = 0xC00, the word at +0x15C = 0x200, f158 = 0x02000200, f44 = 0x1640, f46 = -0x10B0,
 * f4C = -0x40, f4E = 0x30, f48, f50, f78 and f10 to 0, calls func_800322A8(r, 0, 0) and f08 += 1. */
#ifdef NON_MATCHING
void func_80115524(StgRec *r) {
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, 0);
    r->f56 = 0xC00;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout */
    r->f44 = 0x1640;
    r->f46 = -0x10B0;
    r->f4C = -0x40;
    r->f78 = 0;
    r->f10 = 0;
    r->f158 = 0x02000200;
    r->f48 = 0;
    r->f4E = 0x30;
    r->f50 = 0;
    func_800322A8((u8 *)r, 0, 0);
    r->f08 += 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80115524);
#endif

/* Calls func_80032488(rec_ptr). */
void func_801155C8(StgRec *h) {
    void *rec_ptr = (void *)h;
    func_80032488(rec_ptr);
}

/* Calls func_8002FEA4(r, f44, 0, 0), subtracts f46 << 12 from f20 and sets pos.y = f20 >> 16, then f44 += f4C, f46 += f4E, f48 += f50
 * and calls func_80032488(r). */
void func_801155E8(StgRec *r) {
    s32 t;

    func_8002FEA4((u8 *)r, r->f44, 0, 0);
    t = (s32)r->f20 - ((u32)r->f46 << 12);
    r->f20 = t;
    r->pos.y = t >> 16;
    r->f44 = r->f44 + r->f4C;
    r->f46 = r->f46 + r->f4E;
    r->f48 = r->f48 + r->f50;
    func_80032488(r);
}

/* Sets f4C = -0x40 and f08 = 4, then calls func_80032488(r). */
void func_80115670(StgRec *h) {
    u8 *rec_bytes = (u8 *)h;
    h->f4C = -0x40;
    h->f08 = 4;
    func_80032488(rec_bytes);
}

/* Adds f4C, f4E and f50 to f44, f46 and f48 (16 bit), calls func_8002FEA4(r, -f44, 0, 0), subtracts f46 << 12 from f20, sets
 * pos.y = f20 >> 16 and calls func_80032488(r). Then, in the record at D_800C4C70, sets fix.x = f1C, fix.y = f20 + 0x02600000,
 * fix.z = f24 and calls func_80030150(&fix, &pos). */
void func_8011569C(StgRec *r) {
    StgMove *o;
    s32 t;

    *(u16 *)&r->f44 = *(u16 *)&r->f44 + *(u16 *)&r->f4C;
    *(u16 *)&r->f46 = *(u16 *)&r->f46 + *(u16 *)&r->f4E;
    *(u16 *)&r->f48 = *(u16 *)&r->f48 + *(u16 *)&r->f50;
    func_8002FEA4((u8 *)r, (s32)(s16)((s32)*(u16 *)&r->f44 * -1), 0, 0);
    t = r->f20 - (s32)((u32)r->f46 << 12);
    r->f20 = t;
    r->pos.y = t >> 16;
    func_80032488((u8 *)r);
    o = PS1_P(StgMove, D_800C4C70);
    o->fix.x = r->f1C;
    o->fix.y = (s32)(r->f20 + 0x02600000);
    o->fix.z = r->f24;
    func_80030150(((StgMotionArr *)o)->fix.values, ((StgMotionArr *)o)->pos.values);
}

/* Calls the handler D_80125568[f3](record); f3 is the index byte of the StgFx header. */
void func_80115764(ObjHdr *h) {
    StgFx *fx_rec = (StgFx *)h;
    PS1_FN(StgFxFn, D_80125568[fx_rec->f3])(fx_rec);
}

/* When f08 == 0: ORs 2 into f00, calls func_8002F9C4(r, 0), sets f158 = 0x04000400, the word at +0x15C = 0x400, f15E = 0x4210, f56 = 0x8C0,
 * calls func_800322A8(r, 3, 0) and f08 += 1. Every call: fFC = 0xB when (D_800C4C58 & 7) >= 4, else 1; copies the 8 bytes at +0x14 to
 * +0x2C, the 16 bytes at +0x1C to +0x34 and the 8 bytes at +0x54 to +0x5C; calls func_80032488(r). */
#ifdef NON_MATCHING
void func_801157A0(StgFx *h) {
    StgRec *r = (StgRec *)h;

    if (r->f08 == 0) {
        r->f00 |= 2;
        func_8002F9C4((u8 *)r, 0);
        r->f158 = 0x04000400;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)r + 0x15C) = 0x400; /* PS1-layout: a word over f15C and f15E */
        r->f15E = 0x4210;
        r->f56 = 0x8C0;
        func_800322A8((u8 *)r, 3, 0);
        r->f08 = r->f08 + 1;
    }
    /* the store is repeated in each arm: a ?: or one shared local takes v1 instead of v0 */
    if ((D_800C4C58 & 7) >= 4) {
        r->fFC = 0xB;
    } else {
        r->fFC = 1;
    }
    *(Bytes8 *)((u8 *)r + 0x2C) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
    *(Quad4 *)((u8 *)r + 0x34) = *(Quad4 *)((u8 *)r + 0x1C); /* PS1-layout */
    *(Bytes8 *)((u8 *)r + 0x5C) = *(Bytes8 *)((u8 *)r + 0x54); /* PS1-layout */
    func_80032488((u8 *)r);
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_801157A0);
#endif

extern u32 D_8012556C[];

/* Sets f15E = 0x4210; when f00 has the mask 0x02 set it calls func_8002C8CC(r, 0x30, 0x200, 0); calls the handler D_8012556C[f08](record);
 * then calls func_80051B68(r, 3, -1, 0) when f09 is nonzero and func_80051B68(r, 1, -1, 0) otherwise. */
void func_801158B8(ObjHdr *h) {
    ((StgRec *)h)->f15E = 0x4210;
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    PS1_FN(StgFn, D_8012556C[((StgRec *)h)->f08])(((StgRec *)h));
    /* the call sits in both arms: one call with a selected a1 (s32 local) moves the a0 copy out of the branch delay slot (4 lines differ) */
    if (((StgRec *)h)->f09 != 0) {
        func_80051B68((u8 *)((StgRec *)h), 3, -1, 0);
    } else {
        func_80051B68((u8 *)((StgRec *)h), 1, -1, 0);
    }
}

/* The same function as st05's func_8011A87C (identical asm: tools/families.py). */
/* Set-up: sets f00 mask 0x02, calls func_8002F9C4, sets f158..f15E, clears the motion fields and copies pos and rotation into
 * the StgMove pos2/rot2/fix2 copies; calls func_800322A8(r, f0E, 0) and steps f08. */
#ifdef NON_MATCHING
void func_8011594C(StgRec *r) {
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, NULL);
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout: word store over the halfwords f15C/f15E, as the original stores it */
    r->f54 = 0;
    r->f58 = 0;
    r->f78 = 0;
    r->f10 = 0;
    r->f44 = 0;
    r->f46 = 0;
    r->f1C = (u32)r->pos.x << 0x10;
    /* `arg0->pos.y` is read 2 times: cached in a local it gives 37 differing lines (268 -> 264 B) (formlint) */
    r->f20 = (u32)r->pos.y << 0x10;
    ((StgMove *)r)->pos2.y = r->pos.y;
    /* `arg0->pos.z` is read 2 times: cached in a local it gives 33 differing lines (268 -> 264 B) (formlint) */
    r->f24 = (u32)r->pos.z << 0x10;
    r->f15E = 0x4210;
    ((StgMove *)r)->pos2.z = r->pos.z;
    ((StgMove *)r)->rot2.x = r->f54;
    ((StgMove *)r)->rot2.y = r->f56;
    ((StgMove *)r)->rot2.z = r->f58;
    ((StgMove *)r)->fix2.x = r->f1C;
    ((StgMove *)r)->fix2.y = r->f20;
    ((StgMove *)r)->fix2.z = r->f24; /* store order kept for the match: fix2.z before pos2.x */
    ((StgMove *)r)->pos2.x = r->pos.x;
    r->f48 = 0;
    r->f4C = 0;
    r->f4E = 0;
    r->f50 = 0;
    r->f09 = 0;
    func_800322A8((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
    r->f08 = r->f08 + 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_8011594C);
#endif

/* Calls func_8002FEA4(r, f44, 0, 0). When f0D is 0 calls func_80032488(r); otherwise calls func_800322A8(r, f0E, 0) and sets f0D = 0. */
void func_80115A58(StgRec *r) {
    func_8002FEA4((u8 *)r, r->f44, 0, 0);
    if (r->f0D == 0) {
        func_80032488(r);
        return;
    }
    func_800322A8((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

/* Per-frame handler. Copies pos to pos2, fix.x/y/z/w to fix2 and rot to rot2; calls the handler D_80125580[f08](record, fix.w);
 * when f00 has the mask 0x02 set calls func_8002C8CC(r, 0xC, 0x200, 0). When f0B is nonzero calls func_80032488(r); otherwise sets f0B = 1. */
void func_80115ABC(ObjHdr *obj) {
    s32 fx, fy, fz;
    s32 temp_a1;
    u8 temp_v0;

    *(Bytes8 *)&((StgMove *)((StgRec *)obj))->pos2 = *(Bytes8 *)&((StgMove *)((StgRec *)obj))->pos; /* PS1-layout */
    fx = ((StgMove *)((StgRec *)obj))->fix.x;
    fy = ((StgMove *)((StgRec *)obj))->fix.y;
    fz = ((StgMove *)((StgRec *)obj))->fix.z;
    temp_a1 = ((StgMove *)((StgRec *)obj))->fix.w;
    ((StgMove *)((StgRec *)obj))->fix2.x = fx;
    ((StgMove *)((StgRec *)obj))->fix2.y = fy;
    ((StgMove *)((StgRec *)obj))->fix2.z = fz;
    ((StgMove *)((StgRec *)obj))->fix2.w = temp_a1;
    *(Bytes8 *)&((StgMove *)((StgRec *)obj))->rot2 = *(Bytes8 *)&((StgMove *)((StgRec *)obj))->rot; /* PS1-layout */
    PS1_FN(StgFn3, D_80125580[((StgRec *)obj)->f08])(((StgRec *)obj), temp_a1);
    if (((StgRec *)obj)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)obj), 0xC, 0x200, 0);
    }
    temp_v0 = ((StgRec *)obj)->f0B;
    if (temp_v0 != 0) {
        func_80032488((u8 *)((StgRec *)obj));
        return;
    }
    ((StgRec *)obj)->f0B = (u8)(temp_v0 + 1);
}

/* Initialiser; spare is unused. Clears f54, f56 and f58, sets f64 = 0x80, ORs 2 into f00, f66 = (rand() & 0xF) - 8, calls func_8002F9C4(r, 0),
 * f158 = 0x01800180, the word at +0x15C = 0x180, f15E = 0x4210, f78 = 0, pos.y = func_80048E6C(r) - 0x64 (also shifted left 16 into f20),
 * copies pos to +0x364, clears f6E, fB0 and fB2, sets f44 = 0x10, f46 = 0, f48 = 0, the s16 at +0x34C = (rand() & 0x7F) | 1, calls
 * func_800322A8(r, 0, 0), sets f08 = 1 and f0B = 0. */
#ifdef NON_MATCHING
void func_80115BAC(StgRec *r, s32 spare) {
    s16 new_y;

    r->f54 = 0;
    r->f56 = 0;
    r->f58 = 0;
    r->f64 = 0x80;
    r->f00 |= 2;
    r->f66 = (s16) ((rand() & 0xF) - 8);
    func_8002F9C4((u8 *)r, NULL);
    r->f158 = 0x01800180;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x180; /* PS1-layout */
    r->f15E = 0x4210;
    r->f78 = 0;
    new_y = func_80048E6C((u8 *)r) - 0x64;
    r->pos.y = new_y;
    r->f20 = (u32)(s32)new_y << 0x10;
    *(StgPos *)((u8 *)r + 0x364) = r->pos; /* PS1-layout */
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->f44 = 0x10;
    r->f46 = 0;
    r->f48 = 0;
    *(s16 *)((u8 *)r + 0x34C) = (s16) ((rand() & 0x7F) | 1); /* PS1-layout */
    func_800322A8((u8 *)r, 0, 0);
    r->f08 = 1;
    r->f0B = 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80115BAC);
#endif

/* spare is unused. f56 = (f56 + f66) & 0xFFF; decrements sub.f4 and, at 0, sets f08 = 3 and f09 = 0; then calls func_80115E04(r). */
void func_80115CAC(StgRec *r, s32 spare) {
    r->f56 = ((u16)r->f56 + (u16)r->f66) & 0xFFF;
    if (--r->sub.f4 == 0) {
        r->f08 = 3;
        r->f09 = 0;
    }
    func_80115E04(r);
}

/* arg1 is unused. Stores func_800302E4(&pos, +0x364) >> 7 in the word at +0x350, then switches on f09.
 * Case 0: when that value (unsigned) is >= f0D (a signed byte, sign-extended) and f0D is nonzero, f09 += 1; otherwise falls into the reset.
 * Case 1: f56 = (f56 + func_80031BEC(&pos, +0x364, f56, f64)) & 0xFFF; stays while the value is >= 2, otherwise does the reset.
 * Reset: func_80115EE0(r), f08 = 1, f09 = 0. Ends with func_80115E04(r). */
void func_80115D04(StgRec *r, s32 arg1) {
    s32 temp_v0;
    s8 temp_v1_2;
    u8 temp_a0;

    temp_v0 = func_800302E4((u8 *)&r->pos, (u8 *)r + 0x364 /* PS1-layout */) >> 7;
    *(s32 *)((u8 *)r + 0x350) = temp_v0; /* PS1-layout */
    temp_a0 = r->f09;
    switch (temp_a0) {
    case 0:
        temp_v1_2 = r->f0D;
        if (((u32)temp_v0 >= (u32)temp_v1_2) && (temp_v1_2 != 0)) {
            r->f09 = temp_a0 + 1;
            break;
        }
        goto reset_state;
    case 1:
        r->f56 = ((u16)r->f56 + func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)((u8 *)r + 0x364), r->f56, r->f64)) & 0xFFF; /* PS1-layout */
        if ((u32)*(s32 *)((u8 *)r + 0x350) >= 2U) { /* PS1-layout */
            break;
        }
reset_state:
        func_80115EE0(r);
        r->f08 = 1;
        r->f09 = 0;
        break;
    }
    func_80115E04(r);
}

/* spare is unused. Calls func_80031824(r). */
void func_80115DE4(StgRec *r, s32 spare) {
    func_80031824((u8 *)r);
}

extern u16 D_80125590[];

/* A stage object keeps near the ground height func_80048E6C returns for it: it moves by its own step (f44, f46), and when func_80048DAC says it has left
 * (non-zero) the record is freed. Otherwise the height y at +0x16 is compared with the ground g: more than 0x64 above it, y drops to the ground plus a jitter
 * (0..7 table entries from the scratchpad's random halfword) less 0x64 and the step f46 is -0x10; more than 0x190 below it, y rises to the ground plus the jitter
 * less 0x190 and f46 is 0x10; in between y only gets the jitter added. */
void func_80115E04(StgRec *r) {
    s32 ground;
    s16 g; /* the ground height narrowed to a halfword for the compares; the sum uses the raw result */
    s16 y; /* a halfword: as an s32 the compares and the sums change (17 listing lines) */
    s32 jit;
    s32 lim;

    func_8002FEA4((u8 *)r, r->f44, r->f46, 0);
    if (func_80048DAC(&r->pos) != 0) {
        func_80031824((u8 *)r);
        return;
    }
    ground = func_80048E6C((u8 *)r);
    g = ground;
    jit = D_80125590[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7];
    y = r->pos.y;
    lim = 0x64; /* matching form: the two offsets (0x64, 0x190) share one variable; as literals the first arm adds its operands in the other order */
    if (y > g - lim) {
        r->pos.y = ground + (jit - lim);
        r->f46 = -0x10;
        return;
    }
    lim = 0x190;
    if (y < g - lim) {
        r->pos.y = ground + (jit - lim);
        r->f46 = 0x10;
        return;
    }
    r->pos.y = y + jit;
}

/* Sets sub.f4 = (rand() & 0x7F) | 1, f46 = (rand() & 0xF) + 8 and f66 = (rand() & 0xF) - 8. */
void func_80115EE0(StgRec *r) {
    r->sub.f4 = (rand() & 0x7F) | 1;
    r->f46 = (rand() & 0xF) + 8;
    r->f66 = (rand() & 0xF) - 8;
}

/* An ObjCall handler: runs the state handler D_801255A0[f09], calls func_80032488(rec) when f0D is 0, then calls func_80116AD4(rec, &f4E0). */
#ifdef NON_MATCHING
/* FUNCTIONAL: forming the sub-record address at its final use removes D7: 108 / 116 B,
 * with no saved sub-record pointer (m7-families18 r2; st17 func_8010787C has the same device). */
void func_80115F34(ObjHdr *hdr) {
    PS1_FN(StgFn, D_801255A0[((StgRec *)hdr)->f09])((StgRec *)hdr);
    if (((StgRec *)hdr)->f0D == 0) {
        func_80032488((StgRec *)hdr);
    }
    func_80116AD4((StgRec *)hdr, ((StgRec *)hdr)->f4E0);
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80115F34);
#endif

/* f54 = 0, f58 = 0, the halfword at +0x18 = -0x32, mask 0x02 of f00 set, func_8002F9C4(record,
 * NULL), func_800322A8(record, 1, 0), func_80116A8C(record, record + 0x4E0, 0), the word f158 =
 * 0x02000200, the word at +0x15C = 0x42100200, f09 = 1, f0D += 1, state += 1. */
#ifdef NON_MATCHING
void func_80115FA8(StgRec *r) {
    r->f54 = 0;
    r->f58 = 0;
    *(s16 *)((u8 *)r + 0x18) = -0x32; /* PS1-layout */
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, NULL);
    func_800322A8((u8 *)r, 1, 0);
    func_80116A8C(r, (StgTabRec *)((u8 *)r + 0x4E0), 0); /* PS1-layout */
    r->f158 = 0x02000200; /* stored before f15C and f09: the other order puts the lui of 0x2000200 after the 0x42100200 pair (4 lines differ) */
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x42100200; /* PS1-layout */
    r->f09 = 1;
    r->f0D++;
    r->state++;
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80115FA8);
#endif

/* When state is 0: func_800322A8(r, 1, 0), func_80116A8C(r, the StgTabRec at +0x4E0, 0), f10C = 0x14, state += 1.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0cd0f24bf is the equivalence proof. */
#ifdef NON_MATCHING
void func_80116048(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        func_800322A8((u8 *)r, 1, 0);
        func_80116A8C(r, tab_rec, 0);
        r->f10C = 0x14;
        r->state++;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116048);
#endif

/* When state is 0: func_800322A8(r, 1, 0), func_80116A8C(r, the StgTabRec at +0x4E0, 1), state += 1.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_801160B4(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)((u8 *)r + 0x4E0); /* PS1-layout */
    if (r->state == 0) {
        func_800322A8((u8 *)r, 1, 0);
        func_80116A8C(r, tab_rec, 1);
        r->state++;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_801160B4);
#endif

/* When state is 0: func_800322A8(r, 2, 0), f10C = 5, func_80116A8C(r, the StgTabRec at +0x4E0, 2), state += 1.
 * Every call, switching on D_800C4C58: 0x78 calls func_80116A8C(..., 4), 0xF0 calls it with 5, and 0x91, 0x73 and 0x172 call it with 3.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_8011611C(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)((u8 *)r + 0x4E0); /* PS1-layout */
    if (r->state == 0) {
        func_800322A8((u8 *)r, 2, 0);
        r->f10C = 5;
        func_80116A8C(r, tab_rec, 2);
        r->state++;
    }
    switch (D_800C4C58) {
    case 0x78:
        func_80116A8C(r, tab_rec, 4);
        break;
    case 0xF0:
        func_80116A8C(r, tab_rec, 5);
        break;
    case 0x91:
    case 0x73:
    case 0x172:
        func_80116A8C(r, tab_rec, 3);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_8011611C);
#endif

/* When state is 0: func_800322A8(r, 3, 0), func_80116A8C(r, the StgTabRec at +0x4E0, 6), state += 1. Every call: when D_800C4C58 == 0x23A, func_80116A8C(..., 7).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0cd0f24bf is the equivalence proof. */
#ifdef NON_MATCHING
void func_8011620C(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        func_800322A8((u8 *)r, 3, 0);
        func_80116A8C(r, tab_rec, 6);
        r->state++;
    }
    if (D_800C4C58 == 0x23A) {
        func_80116A8C(r, tab_rec, 7);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_8011620C);
#endif

/* When state is 0: func_800322A8(r, 4, 0), func_80116A8C(r, the StgTabRec at +0x4E0, 8), f0D += 1, state += 1.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80116294(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)((u8 *)r + 0x4E0); /* PS1-layout */
    if (r->state == 0) {
        func_800322A8((u8 *)r, 4, 0);
        func_80116A8C(r, tab_rec, 8);
        r->f0D++;
        r->state++;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116294);
#endif

/* When state is 0: func_800322A8(r, 5, 0), the byte at +0x118 = 0x16, func_80116A8C(r, the StgTabRec at +0x4E0, 9), state += 1.
 * Every call: when D_800C4C58 == 0x1E, func_80116A8C(..., 0xA).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80116304(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)((u8 *)r + 0x4E0); /* PS1-layout */
    if (r->state == 0) {
        func_800322A8((u8 *)r, 5, 0);
        *((u8 *)r + 0x118) = 0x16; /* PS1-layout */
        func_80116A8C(r, tab_rec, 9);
        r->state++;
    }
    if (D_800C4C58 == 0x1E) {
        func_80116A8C(r, tab_rec, 0xA);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116304);
#endif

/* When state is 0: func_800322A8(r, 6, 0), the byte at +0x118 = 0x15, func_80116A8C(r, the StgTabRec at +0x4E0, 0xB), state += 1.
 * Every call: when D_800C4C58 == 0xF2, func_80116A8C(..., 0).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80116394(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)((u8 *)r + 0x4E0); /* PS1-layout */
    if (r->state == 0) {
        func_800322A8((u8 *)r, 6, 0);
        *((u8 *)r + 0x118) = 0x15; /* PS1-layout */
        func_80116A8C(r, tab_rec, 0xB);
        r->state++;
    }
    if (D_800C4C58 == 0xF2) {
        func_80116A8C(r, tab_rec, 0);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116394);
#endif

/* When state is 0: pos = (-0x39, 0x1D, -0x352), func_80116A8C(r, the StgTabRec at +0x4E0, 0xC), state += 1. */
void func_80116424(StgRec *r) {
    StgTabRec *t = (StgTabRec *)r->f4E0;

    if (r->state == 0) {
        r->pos.x = -0x39;
        r->pos.y = 0x1D;
        r->pos.z = -0x352;
        func_80116A8C(r, t, 0xC);
        r->state++;
    }
}

/* When state is 0: pos = (0, 0, -0x32), func_800322A8(r, 7, 0), func_80116A8C(r, the StgTabRec at +0x4E0, 0xD), state += 1.
 * Every call: when D_800C4C58 == 0x78, func_80116A8C(..., 0xE).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0cd0f24bf is the equivalence proof. */
#ifdef NON_MATCHING
void func_80116488(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        ((StgMove *)r)->pos.x = 0;
        ((StgMove *)r)->pos.y = 0;
        ((StgMove *)r)->pos.z = -0x32;
        func_800322A8((u8 *)r, 7, 0);
        func_80116A8C(r, tab_rec, 0xD);
        r->state++;
    }
    if (D_800C4C58 == 0x78) {
        func_80116A8C(r, tab_rec, 0xE);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116488);
#endif

/* When state is 0: func_800322A8(r, 8, 0), the byte at +0x118 = 8, state += 1. */
void func_80116520(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 8, 0);
        r->pad115[3] = 8;
        r->state += 1;
    }
}

/* When state is 0: func_800322A8(r, 9, 0), func_80116A8C(r, the StgTabRec at +0x4E0, 0xF), state += 1. Then when D_800C4C58 is 0x4B, f0D += 1; when it is 0x5C, func_80116A8C(r, tab, 0x11).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80116570(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab;

    tab = (StgTabRec *)((u8 *)r + 0x4E0); /* PS1-layout */
    if (r->state == 0) {
        func_800322A8((u8 *)r, 9, 0);
        func_80116A8C(r, tab, 0xF);
        r->state++;
    }
    if (D_800C4C58 == 0x4B) {
        r->f0D++;
    }
    if (D_800C4C58 == 0x5C) {
        func_80116A8C(r, tab, 0x11);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116570);
#endif

extern s16 D_8012BA98;

/* When state is 0: func_800322A8(r, 0xA, 0), func_80116A8C(r, the StgTabRec at +0x4E0, 6), D_8012BA98 = f56 = 0x400, state += 1. D_800C4C58 of 0x10E calls func_80116A8C(r, tab, 0x13), 0x15E calls it with 7. Every call: f56 -= 0x10 (0 wraps to 0xFF0), D_8012BA98 += 0x10 (0x1000 wraps to 0), then pos.x = ((rcos(D_8012BA98) << 7) >> 12) + 0x32 and pos.z = ((rsin(D_8012BA98) << 7) >> 12) - 0xFA.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_8011661C(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab;

    tab = (StgTabRec *)((u8 *)r + 0x4E0); /* PS1-layout */
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0xA, 0);
        func_80116A8C(r, tab, 6);
        D_8012BA98 = 0x400;
        r->f56 = 0x400;
        r->state++;
    }
    switch (D_800C4C58) {
    case 0x10E:
        func_80116A8C(r, tab, 0x13);
        break;
    case 0x15E:
        func_80116A8C(r, tab, 7);
        break;
    }
    if (r->f56 == 0) {
        r->f56 = 0xFF0;
    } else {
        r->f56 = r->f56 - 0x10;
    }
    if (D_8012BA98 == 0x1000) {
        D_8012BA98 = 0;
    } else {
        D_8012BA98 += 0x10;
    }
    r->pos.x = ((s32)((u32)rcos(D_8012BA98) << 7) >> 12) + 0x32;
    r->pos.z = ((s32)((u32)rsin(D_8012BA98) << 7) >> 12) - 0xFA;
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_8011661C);
#endif

/* When state is 0: func_800322A8(r, 0xB, 0), pos = (0x28, 0, -0x78), f56 = 0x400, func_80116A8C(r, the StgTabRec at +0x4E0, 0x15), state += 1. While D_800C4C58 < 0xA, pos.x -= 4.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0cd0f24bf is the equivalence proof. */
#ifdef NON_MATCHING
void func_80116760(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0xB, 0);
        ((StgMove *)r)->pos.x = 0x28;
        ((StgMove *)r)->pos.z = -0x78;
        ((StgMove *)r)->pos.y = 0;
        r->f56 = 0x400;
        func_80116A8C(r, tab_rec, 0x15);
        r->state++;
    }
    if (D_800C4C58 < 0xA) {
        ((StgMove *)r)->pos.x -= 4;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116760);
#endif

/* When state is 0: func_800322A8(r, 0xC, 0), pos = (0x14, 0, -0x46), f54 = f56 = f58 = 0, func_80116A8C(r, the StgTabRec at +0x4E0, 0x17), func_80032488(r), state += 1. D_800C4C58 of 0x8E calls func_80116A8C(r, tab, 0x1A), 0xA5 calls it with 0x17.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0cd0f24bf is the equivalence proof. */
#ifdef NON_MATCHING
void func_8011680C(StgRec *h) {
    /* device: early address held across calls (D7), refused */
    void *tab_rec;
    s32 cnt_val;

    tab_rec = h->f4E0;
    if (h->state == 0) {
        func_800322A8((u8 *)h, 0xC, 0);
        h->pos.x = 0x14;
        h->f54 = 0;
        h->f56 = 0;
        h->f58 = 0;
        h->pos.y = 0;
        h->pos.z = -0x46;
        func_80116A8C((u8 *)h, (StgTabRec *)tab_rec, 0x17);
        func_80032488((u8 *)h);
        h->state = (u8)(h->state + 1);
    }
    cnt_val = D_800C4C58;
    if (cnt_val == 0x8E) {
        func_80116A8C((u8 *)h, tab_rec, 0x1A);
        cnt_val = D_800C4C58;
    }
    if (cnt_val == 0xA5) {
        func_80116A8C((u8 *)h, (StgTabRec *)tab_rec, 0x17);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_8011680C);
#endif

/* When state is 0: func_800322A8(r, 0xD, 0), state += 1. */
void func_801168E0(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0xd, 0);
        r->state++;
    }
}

/* When state is 0: func_800322A8(r, 0x10, 0), func_80116A8C(r, the StgTabRec at +0x4E0, 0), state += 1.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_8011692C(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)((u8 *)r + 0x4E0); /* PS1-layout */
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x10, 0);
        func_80116A8C(r, tab_rec, 0);
        r->state++;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_8011692C);
#endif

/* When state is 0: func_800322A8(r, 0x11, 0), func_80116A8C(r, the StgTabRec at +0x4E0, 0x18), state += 1. Then when D_800C4C58 is 0x23A, f0D += 1; when it is 0x258, func_80116A8C(r, tab, 0x19).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0cd0f24bf is the equivalence proof. */
#ifdef NON_MATCHING
void func_80116994(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *tab_rec;

    tab_rec = (StgTabRec *)r->f4E0;
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0x11, 0);
        func_80116A8C(r, tab_rec, 0x18);
        r->state++;
    }
    if (D_800C4C58 == 0x23A) {
        r->f0D++;
    }
    if (D_800C4C58 == 0x258) {
        func_80116A8C(r, tab_rec, 0x19);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116994);
#endif

/* When state is 0: func_800322A8(r, 0xF, 0), state += 1. */
void func_80116A40(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 0xf, 0);
        r->state++;
    }
}

/* Resets the StgTabRec tab_rec: f00 = f04 = f06 = f0A = 0, f02 = f08 = -1, then f0C = D_801257A4[tab_idx] and f10 = D_80125810[tab_idx] (two table pointers picked by index). spare is unused. */
void func_80116A8C(void *spare, StgTabRec *tab_rec, s32 tab_idx) {
    tab_rec->f04 = 0;
    tab_rec->f00 = 0;
    tab_rec->f0A = 0;
    tab_rec->f06 = 0;
    tab_rec->f08 = -1;
    tab_rec->f02 = -1;
    tab_rec->f0C = D_801257A4[tab_idx];
    tab_rec->f10 = D_80125810[tab_idx];
}

/* Steps the two sequences of the StgTabRec arg1 (arg0 is the StgRec owning it). Each sequence is a u16 list reached through f0C (cursor f04, current value f00, last value f02) and f10 (cursor f0A, value f06, last value f08). Per list: unless the next entry is 0x3FFF, advance the cursor, wrapping it to 0 when the next entry is 0x7FFF; load the entry at the cursor; when it differs from the last value, func_8002D320(arg0->f88, 0x110010 (0x130012 for the f10 list), func_8002D404(value, 0x2A, 0x40, 6)); then save the value as the last one. */
void func_80116AD4(void *arg0, void *arg1) {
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

/* Copies pos/fix/rot to pos2/fix2/rot2 and fAC to fAD, then calls the handler D_8012587C[f08](r, D_800C4C48, r + 0x440). When fAC changed, func_800322A8(r, fAC, 0), else func_80032488(r). When pos.y >= -0x7FF, func_8002C8CC(r, 0x100, 0x200, 0). */
void func_80116C20(ObjHdr *h) {
    StgRec *stg_rec = (StgRec *)h;
    u8 anim_id; /* u8: u32 or s32 differ in 1 line */

    ((StgMove *)stg_rec)->pos2 = ((StgMove *)stg_rec)->pos;
    ((StgMove *)stg_rec)->fix2 = ((StgMove *)stg_rec)->fix;
    ((StgMove *)stg_rec)->rot2 = ((StgMove *)stg_rec)->rot;
    stg_rec->fAD = stg_rec->fAC; /* fAC reread: a cached local differs in 48 lines, 264 -> 268 B */
    PS1_FN(StgFnScene, D_8012587C[stg_rec->f08])(stg_rec, D_800C4C48, (u8 *)stg_rec + 0x440); /* PS1-layout: dispatcher arg at +0x440 */
    anim_id = stg_rec->fAC;
    if (anim_id != stg_rec->fAD) {
        func_800322A8((u8 *)stg_rec, (s32)anim_id, 0);
    } else {
        func_80032488((u8 *)stg_rec);
    }
    if (stg_rec->pos.y >= -0x7FF) {
        func_8002C8CC((u8 *)stg_rec, 0x100, 0x200, 0);
    }
}

void func_8002F9EC(u8 *, u8 *);

/* Init step of the f08 dispatch (called through D_8012587C[f08]; tab_bytes is the StgTabRec at +0x440): f00 |= 2, func_8002F9EC(r, 0), f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210, f78 = fAC = f09 = 0, fAD = 0xFF, tab_bytes->f00 = 0. pos.y += func_80048E6C(r), tab_bytes->f02 = pos.y, f20 = pos.y << 16, f08 += 1. */
#ifdef NON_MATCHING
void func_80116D28(StgRec *r, u8 *spare, u8 *tab_bytes) {
    s16 y; /* narrow: widening it to s32 changes 1 line (formlint) */

    r->f00 |= 2;
    func_8002F9EC((u8 *)r, (u8 *)0);
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout: one word store over f15C/f15E, as the original does */
    r->f15E = 0x4210;
    r->f78 = 0;
    r->fAC = 0;
    r->fAD = 0xFF;
    ((StgTabRec *)tab_bytes)->f00 = 0;
    y = ((StgMove *)r)->pos.y + func_80048E6C((u8 *)r);
    ((StgMove *)r)->pos.y = y;
    ((StgTabRec *)tab_bytes)->f02 = y;
    r->f09 = 0;
    r->f20 = (u32)(s32)((StgMove *)r)->pos.y << 0x10;
    r->f08++;
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116D28);
#endif
